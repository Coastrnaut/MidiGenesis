// MG-3655: the Claude API route for the AI verbs. See include/midigenesis/ai/api_verb_route.h.
#include "midigenesis/ai/api_verb_route.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <thread>

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"

namespace mg::ai::apiroute {
namespace fs = std::filesystem;

namespace {

Error bad(const std::string& code, const std::string& message) { return Error{code, message}; }

std::int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::int64_t ceilMicros(double usd) {
    if (!(usd >= 0) || !std::isfinite(usd)) return -1;
    return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6));
}

// MG-4776: a song's calls.jsonl as every reader here takes it: the records in order, and the lines that are none (cut off or
// damaged). Such a line may have been any record, so it is counted, never skipped silently and never repaired. A line that a
// newer version wrote (a later schema number or an event word unknown here) is no damage: it is counted on its own.
struct CallsLog {
    struct Record {
        std::size_t line = 0;
        Json json;
    };
    std::vector<Record> records;
    std::vector<RecordLine> damaged, newer;
};
// The number N of the schema `mg.studio_api_call/N`; 0 for any other schema.
int callSchemaVersion(const std::string& schema) {
    const std::string known = kCallSchema, stem = known.substr(0, known.rfind('/') + 1);
    const std::string number = schema.rfind(stem, 0) == 0 ? schema.substr(stem.size()) : std::string();
    if (number.empty() || number.size() > 6 || number.find_first_not_of("0123456789") != std::string::npos) return 0;
    return std::stoi(number);
}
Result<CallsLog> readCalls(const fs::path& file) {
    auto lines = readRecordLines(file);
    if (!lines.ok()) return lines.error();
    CallsLog log;
    for (auto& line : lines.value()) {
        auto j = Json::parse(line.text);
        const bool object = j.ok() && j.value().isObject();
        const std::string event = object ? j.value()["event"].asString() : std::string();
        const int version = object ? callSchemaVersion(j.value()["schema"].asString()) : 0, own = callSchemaVersion(kCallSchema);
        const bool known = event == "open" || event == "close" || event == "resend" || event == "answer";  // "answer": MG-4803
        if (version == own && known && j.value()["call"].isInt()) log.records.push_back({line.number, j.value()});
        else if (version > own || (version == own && !known && !event.empty())) log.newer.push_back(std::move(line));
        else log.damaged.push_back(std::move(line));
    }
    return log;
}

// The highest call number a damaged line still shows, so that no later call gets the same one; 0 when it shows none.
std::int64_t callNumberIn(const std::string& text) {
    std::int64_t n = 0;
    for (const std::string& mark : {std::string("\"call\":"), std::string("api-call-")})
        for (std::size_t at = text.find(mark); at != std::string::npos; at = text.find(mark, at + 1)) {
            std::int64_t v = 0;
            for (std::size_t i = at + mark.size(), k = 0; i < text.size() && k < 15 && text[i] >= '0' && text[i] <= '9'; ++i, ++k) v = v * 10 + (text[i] - '0');
            n = std::max(n, v);
        }
    return n;
}

StructuredRequest requestFor(const Options& o, const std::string& text, const SongContent& content) {
    StructuredRequest req;  // the CLI route's shape: one user turn, no system text, no tools
    req.model = o.model;
    req.content = content;
    req.maxTokens = o.maxOutputTokens;
    req.role = "ai_verb";
    req.turns.push_back(ChatTurn{"user", text, {}, {}, {}});
    return req;
}

std::string usd(std::int64_t micros) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::fixed << std::setprecision(4) << static_cast<double>(micros) / 1e6 << " USD";
    return s.str();
}

// MG-4437: the fingerprint of the question for this model, key and cost limit.
std::string wordingOf(const Options& o) { return sha256Hex(consentText(Preview{o.model, o.keyLabel, {}, 0, o.capMicros}, {})); }

// What the journal books for a failed answer (MG-1079 settle outcomes).
SettleOutcome settleFor(const ProviderFailure& f) {
    switch (f.kind) {
        case FailureKind::SpendLimit: return SettleOutcome::SpendRefused;
        case FailureKind::RateLimited: return SettleOutcome::RateLimited;
        case FailureKind::Offline:
        case FailureKind::PolicyRefused:
        case FailureKind::ConsentRequired:
        case FailureKind::CredentialMissing:
        case FailureKind::RemoteFallbackRefused:
        case FailureKind::LimitExceeded:
        case FailureKind::Unsupported: return f.httpStatus == 0 ? SettleOutcome::NotSent : SettleOutcome::Uncertain;
        case FailureKind::InvalidRequest:
        case FailureKind::Authentication:
        case FailureKind::Permission:
        case FailureKind::NotFound: return f.httpStatus >= 400 || f.httpStatus == 0 ? SettleOutcome::NotSent : SettleOutcome::Uncertain;
        default: return SettleOutcome::Uncertain;
    }
}

}  // namespace

std::string armLabel(const std::string& route, const std::string& sheet, const std::string& model) {
    return route + "/" + sheet + "/" + model;
}

Status checkArmsNotPooled(const std::vector<Json>& records) {
    std::set<std::string> labels;
    for (const auto& r : records) {
        std::string label = r["arm"].asString();
        if (label.empty()) label = r["route"].asString();
        if (label.empty() && r["schema"].asString().rfind("mg.studio_cli", 0) == 0) label = "cli";
        if (label.empty()) label = "unknown";
        labels.insert(label);
    }
    if (labels.size() <= 1) return okStatus();
    std::string names;
    for (const auto& l : labels) names += (names.empty() ? "" : ", ") + l;
    return bad("gen.arms_mixed", "records from different arms are never read as one set (" + names + ")");
}

std::string consentText(const Preview& p, const std::string& song) {
    return "Allow the Claude API for the song \"" + song + "\"?\n\nModel: " + p.model + "\nKey: " + p.keyLabel + "\nCost limit: " + usd(p.capMicros) +
           "\nWorst case of this request: " + usd(p.worstMicros) +
           "\n\nEach request is shown before it is sent. Nothing is sent again by itself. A song with a part marked private is never sent.";
}

std::string projectKey(const std::string& projectId) { return sha256Hex(projectId).substr(0, 16); }

std::string limitLockName(const fs::path& folder) {
    std::error_code ec;
    return "mg-claude-api-limit-" + sha256Hex(fs::absolute(folder, ec).lexically_normal().generic_string()).substr(0, 16);
}

namespace {
OpenCall openCallOf(const Json& j);  // MG-4716, below
}  // namespace

std::vector<OpenCall> openCalls(const fs::path& folder) {
    std::vector<OpenCall> out;
    std::error_code ec;
    const fs::path projects = folder / "projects";
    if (!fs::is_directory(projects, ec)) return out;
    std::vector<fs::path> dirs;
    for (const auto& e : fs::directory_iterator(projects, ec)) if (e.is_directory()) dirs.push_back(e.path());
    std::sort(dirs.begin(), dirs.end());
    for (const auto& d : dirs) {
        std::map<std::int64_t, Json> open;
        const auto log = readCalls(d / "calls.jsonl");
        if (!log.ok()) continue;
        for (const auto& [line, j] : log.value().records) {
            const std::int64_t n = j["call"].asInt();
            if (j["event"].asString() == "open") open[n] = j;
            else if (j["event"].asString() == "close" || j["event"].asString() == "answer") open.erase(n);
        }
        for (const auto& [n, j] : open) out.push_back(openCallOf(j));  // MG-4716 T027: the same fields as openCallsOf
    }
    std::stable_sort(out.begin(), out.end(), [](const OpenCall& a, const OpenCall& b) { return a.at < b.at || (a.at == b.at && a.call < b.call); });
    return out;
}

namespace {
OpenCall openCallOf(const Json& j) {
    OpenCall c{j["id"].asString(), j["call"].asInt(), j["project"].asString(), j["model"].asString(), j["key_label"].asString(), j["at"].asInt()};
    c.worstMicros = j["worst_micros"].isInt() && j["worst_micros"].asInt() >= 0 ? j["worst_micros"].asInt() : -1;  // unknown, never 0
    c.mock = j["mock"].asBool(false);
    c.journal = j["journal"].asString();
    return c;
}

// MG-4803: the calls of one record whose answer arrived and was not kept. The order of the lines doesn't matter.
struct AnswerLines {
    std::map<std::int64_t, Json> open, arrived;
    std::set<std::int64_t> kept;
    void take(const Json& r) {
        const std::string event = r["event"].asString();
        const std::int64_t call = r["call"].asInt();
        if (event == "open") open[call] = r;
        else if (event == "close" && r["answer"].asString() == "arrived") arrived[call] = r;  // no `answer`: an earlier version
        else if (event == "answer") kept.insert(call);
    }
    void addTo(std::vector<AnswerNotKept>& out, const std::string& project, bool newSongsOnly) const {
        for (const auto& [call, close] : arrived) {
            const auto o = open.find(call);
            if (o == open.end() || kept.count(call) || (newSongsOnly && !o->second["unsaved_song"].asBool(false))) continue;
            AnswerNotKept a{o->second["id"].asString(), project, o->second["model"].asString(), o->second["key_label"].asString(), o->second["at"].asInt()};
            if (close["cost_micros"].isInt() && close["cost_micros"].asInt() >= 0) a.costMicros = close["cost_micros"].asInt();
            a.mock = o->second["mock"].asBool(false);
            out.push_back(std::move(a));
        }
        std::stable_sort(out.begin(), out.end(), [](const AnswerNotKept& a, const AnswerNotKept& b) { return a.at < b.at; });
    }
};

// "yyyy-MM-dd HH:mm UTC" of a time in milliseconds since 1970 (days to civil date: H. Hinnant's algorithm).
std::string utcMinute(std::int64_t ms) {
    const std::int64_t minutes = ms / 60000 - (ms % 60000 < 0 ? 1 : 0);
    std::int64_t days = minutes / 1440 - (minutes % 1440 < 0 ? 1 : 0);
    const std::int64_t inDay = minutes - days * 1440;
    days += 719468;
    const std::int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    const std::int64_t doe = days - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const std::int64_t d = doy - (153 * mp + 2) / 5 + 1;
    const std::int64_t m = mp < 10 ? mp + 3 : mp - 9;
    const std::int64_t y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    char buf[64];
    std::snprintf(buf, sizeof buf, "%04lld-%02lld-%02lld %02lld:%02lld UTC", static_cast<long long>(y), static_cast<long long>(m),
                  static_cast<long long>(d), static_cast<long long>(inDay / 60), static_cast<long long>(inDay % 60));
    return buf;
}
}  // namespace

namespace {
// Ruling 367: a song without its record of requests, although its own budget journal holds a reservation or a charge.
// 0: not missing; 1: calls.jsonl gone, the cost record shows requests; 2: calls.jsonl gone, the cost record is damaged or
// can't be read (RECHECK c 3: a send is refused then too, and the notice says so).
int recordMissing(const fs::path& project) {
    std::error_code ec;
    if (fs::exists(project / "calls.jsonl", ec) || ec) return 0;
    const fs::path journal = project / "budget-journal.jsonl";
    const bool journalThere = fs::exists(journal, ec);
    if (ec) return 2;
    if (!journalThere) return 0;  // no journal: nothing was sent
    std::ifstream in(journal, std::ios::binary);
    if (!in) return 2;
    std::stringstream bytes;
    bytes << in.rdbuf();
    const auto details = journalRequestDetails(bytes.str());
    if (!details.ok() || details.value().damaged) return 2;
    return std::any_of(details.value().requests.begin(), details.value().requests.end(), [](const JournalRequestDetail& d) {
               return d.state == JournalRequestState::Reserved || d.state == JournalRequestState::Dispatched || d.state == JournalRequestState::Uncertain ||
                      d.state == JournalRequestState::Charged;
           })
               ? 1
               : 0;
}
}  // namespace

std::string missingRecordText(const std::string& file, bool costUnreadable) {
    if (file.empty()) return file;
    return (costUnreadable ? std::string("This song's record of Claude API requests is missing, and the record of its costs is damaged or can't be read, so "
                                         "earlier requests can't be checked.")
                           : std::string("This song's record of Claude API requests is missing, but the record of its costs shows earlier requests.")) +
           " Nothing is sent for this song until you decide. The missing file is " + file + ". Put it back from a backup. If you have none, look in your Claude account for earlier "
                          "requests, then make an empty file with this name: the studio can send again, and it no longer lists the earlier requests.";
}

namespace {
// The calls of one record that have neither a closing nor an answer line, with the state of their money.
void addOpenCalls(OpenCallsRead& out, const fs::path& folder, const std::string& project, const std::map<std::int64_t, Json>& open,
                  const std::map<std::string, std::int64_t>& resentAt, const std::set<std::string>& reopened) {
    // J4716b N1: the state of each line's reservation, read from its journal's bytes (no lock, no write, no quarantine copy).
    // A settle line alone says nothing: an uncertain settle keeps the money held.
    // RECHECK c 1: each entry keeps the request it names; ids repeat after a new cost record (pot and line number).
    using Entries = std::map<std::string, std::pair<JournalRequestState, std::string>>;
    std::map<fs::path, std::optional<Entries>> journals;  // nullopt: unreadable
    std::set<fs::path> damagedJournals;  // RECHECK small 1: journals with a damaged line (an entry may be in it, unreadable)
    const auto statesOf = [&](const fs::path& path) -> const std::optional<Entries>& {
        auto found = journals.find(path);
        if (found != journals.end()) return found->second;
        std::optional<Entries> states = Entries{};
        std::error_code je;
        if (fs::exists(path, je)) {
            std::ifstream jin(path, std::ios::binary);
            std::stringstream bytes;
            if (jin) bytes << jin.rdbuf();
            auto details = journalRequestDetails(bytes.str());
            if (!jin || !details.ok()) states.reset();
            else {
                for (const JournalRequestDetail& d : details.value().requests) (*states)[d.id] = {d.state, d.request};
                if (details.value().damaged) damagedJournals.insert(path);
            }
        } else if (je) {
            states.reset();
        }
        return journals.emplace(path, std::move(states)).first->second;
    };
    for (const auto& [n, j] : open) {
        OpenCall c = openCallOf(j);
        // Ruling 329: "sent again by you" only when the new call's open line exists (a resend line alone sent nothing).
        if (auto r = resentAt.find(c.id); r != resentAt.end() && reopened.count(c.id) == 1) c.resentAt = r->second;
        if (const auto path = journalPathFor(folder, j)) {
            const auto& states = statesOf(*path);
            c.journalFile = fs::relative(*path, folder).generic_string();
            // Ruling 329: in no journal, so not counted; possibly charged. RECHECK small 1: beside a damaged line its entry
            // may be there but unreadable, and its amount may still count.
            c.group = damagedJournals.count(*path) == 1 ? OpenCallGroup::EntryDamaged : OpenCallGroup::NotInRecord;
            if (!states) {
                c.group = OpenCallGroup::RecordUnreadable;  // ruling 329: nothing about its money can be known
            } else if (auto s = states->find(j["reservation"].asString());
                       s != states->end() && (s->second.second.rfind("api-call-", 0) != 0 || s->second.second == c.id)) {
                // RECHECK c 1: an entry belongs to this call only when it names this call's request (a block's entry, not
                // named "api-call-N", is matched by its id alone).
                switch (s->second.first) {
                    case JournalRequestState::Uncertain: c.group = OpenCallGroup::NoKnownOutcome; break;
                    case JournalRequestState::Charged: c.group = OpenCallGroup::Booked; break;
                    case JournalRequestState::RateLimited:
                    case JournalRequestState::SpendRefused:
                    case JournalRequestState::NotSent: c.group = OpenCallGroup::NoCharge; break;
                    default: c.group = OpenCallGroup::Held; break;  // reserved, dispatched, or a block's released state: held
                }
            }
        }
        if (c.group == OpenCallGroup::Booked && j["answers_recorded"].asBool(false)) {  // MG-4803: answered, and no line says that it was kept
            AnswerNotKept a{c.id, project, c.model, c.keyLabel, c.at};
            a.mock = c.mock;
            out.answersNotKept.push_back(std::move(a));
            continue;
        }
        if (out.newSongs && c.group == OpenCallGroup::NoCharge) continue;  // it would be named at every start for nothing
        out.calls.push_back(std::move(c));
    }
    std::stable_sort(out.calls.begin(), out.calls.end(), [](const OpenCall& a, const OpenCall& b) { return a.at < b.at || (a.at == b.at && a.call < b.call); });
    std::stable_sort(out.answersNotKept.begin(), out.answersNotKept.end(), [](const AnswerNotKept& a, const AnswerNotKept& b) { return a.at < b.at; });
}
}  // namespace

OpenCallsRead openCallsOf(const fs::path& folder, const std::string& projectId) {
    OpenCallsRead out;
    std::error_code ec;
    // Every step only looks: a missing folder or file is no error and nothing is made; one that is there but is not what it
    // should be (or cannot be looked at) is reported as unreadable.
    const fs::path dir = folder / "projects" / projectKey(projectId);
    for (const fs::path& step : {folder, folder / "projects", dir}) {
        const bool there = fs::exists(step, ec);
        if (ec) return out.folderUnreadable = true, out;
        if (!there) return out;
        if (!fs::is_directory(step, ec)) return out.folderUnreadable = true, out;
    }
    const fs::path file = dir / "calls.jsonl";
    const bool there = fs::exists(file, ec);
    if (ec || (there && !fs::is_regular_file(file, ec))) return out.folderUnreadable = true, out;
    if (!there) {
        if (const int m = recordMissing(dir); m != 0) out.missingRecord = pathToUtf8(file), out.missingRecordCostUnreadable = m == 2;  // ruling 367, RECHECK c 3
        return out;
    }
    const auto log = readCalls(file);
    if (!log.ok()) return out.folderUnreadable = true, out;
    for (const RecordLine& line : log.value().damaged) out.damagedLines.push_back(line.number);
    for (const RecordLine& line : log.value().newer) out.newerLines.push_back(line.number);
    std::map<std::int64_t, Json> open;
    AnswerLines answers;  // MG-4803
    std::map<std::string, std::int64_t> resentAt;  // original call id -> the first resend line's time
    std::set<std::string> reopened;                // ids named by `resend_of` on a new call's open line (G-code 2d)
    for (const auto& [line, r] : log.value().records) {
        answers.take(r);
        if (r["event"].asString() == "open") {
            open[r["call"].asInt()] = r;
            if (r["resend_of"].isString()) reopened.insert(r["resend_of"].asString());
        }
        else if (r["event"].asString() == "close" || r["event"].asString() == "answer") open.erase(r["call"].asInt());  // MG-4803: an answer line proves an answer
        else if (r["event"].asString() == "resend") resentAt.emplace(r["resend_of"].asString(), r["at"].asInt());
    }
    answers.addTo(out.answersNotKept, projectKey(projectId), false);
    addOpenCalls(out, folder, projectKey(projectId), open, resentAt, reopened);
    return out;
}
OpenCallsRead newSongAnswersNotKept(const fs::path& folder) {
    OpenCallsRead out;
    out.newSongs = true;
    out.folder = folder / "projects";
    std::error_code ec;
    if (!fs::exists(out.folder, ec)) {
        if (ec) ++out.unreadableRecords;
        return out;
    }
    for (fs::directory_iterator it(out.folder, ec), end; !ec && it != end; it.increment(ec)) {
        const fs::path file = it->path() / "calls.jsonl";
        std::error_code fe;
        if (!fs::exists(file, fe)) {
            if (fe || recordMissing(it->path()) != 0) ++out.unreadableRecords;  // ruling 367: it may have been a new song's
            continue;
        }
        const auto log = fs::is_regular_file(file, fe) ? readCalls(file) : Result<CallsLog>(Error{"route.api.record_unreadable", "no file"});
        if (!log.ok()) {
            ++out.unreadableRecords;
            continue;
        }
        AnswerLines answers;
        std::map<std::int64_t, Json> open;  // requests of a new song without a closing line: no song will ever open to name them
        bool openingLineGone = false;
        for (const auto& [line, r] : log.value().records) {
            answers.take(r);
            const std::string event = r["event"].asString();
            openingLineGone = openingLineGone || ((event == "close" || event == "answer") && answers.open.count(r["call"].asInt()) == 0);
            if (event == "open" && r["unsaved_song"].asBool(false)) open[r["call"].asInt()] = r;
            else if (event == "close" || event == "answer") open.erase(r["call"].asInt());
        }
        answers.addTo(out.answersNotKept, it->path().filename().string(), true);
        addOpenCalls(out, folder, it->path().filename().string(), open, {}, {});
        // A song with a folder names its own damaged lines when it opens; a new song has only this place. A record with no
        // readable opening line may be either.
        const bool newSong = answers.open.empty() || std::any_of(answers.open.begin(), answers.open.end(), [](const auto& o) { return o.second["unsaved_song"].asBool(false); });
        if (newSong && (openingLineGone || !log.value().damaged.empty() || !log.value().newer.empty())) ++out.unreadableRecords;
    }
    if (ec) ++out.unreadableRecords;
    return out;
}

namespace {
// Ruling 367: only the opening line of a request makes the record. A line about call `line["call"]` is refused, inside the record's
// lock, when the record is gone or holds no opening line of it, so that a record that vanished stays noticeable.
RecordCheck lineOfCall(const fs::path& calls, const Json& line) {
    return [calls, call = line["call"].asInt(), text = line.dump()]() -> Result<std::string> {
        std::error_code ec;
        if (!fs::exists(calls, ec) || ec) return bad("route.api.record_missing", "the record of this song's Claude API requests is not there; nothing was written");
        const auto log = readCalls(calls);
        if (!log.ok()) return log.error();
        for (const auto& [n, r] : log.value().records)
            if (r["event"].asString() == "open" && r["call"].asInt() == call) return text;
        return bad("route.api.no_such_call", "the record holds no opening line of this call; nothing was written");
    };
}
}  // namespace

Status recordAnswer(const fs::path& folder, const std::string& project, const std::string& callId, const std::string& way) {
    constexpr std::string_view kPrefix = "api-call-";
    const std::string number = callId.rfind(kPrefix, 0) == 0 ? callId.substr(kPrefix.size()) : std::string();
    if (number.empty() || number.size() > 18 || number.find_first_not_of("0123456789") != std::string::npos)
        return bad("route.api.no_such_call", "\"" + callId + "\" is not the id of a Claude API call");
    if (way != kInSong && way != kInFile && way != kDropped && way != kTold)
        return bad("route.api.unknown_way", "\"" + way + "\" is not a way to keep an answer");
    Json j = Json::object();
    j["schema"] = kCallSchema;
    j["event"] = "answer";
    j["call"] = Json(static_cast<std::int64_t>(std::stoll(number)));
    j["id"] = callId;
    j["way"] = way;
    j["at"] = Json(nowMs());
    RecordAppendOptions ao;
    ao.lockWait = std::chrono::milliseconds(2000);  // on the window's thread; without the line the call is named, the safe side
    const fs::path calls = folder / "projects" / project / "calls.jsonl";
    const auto added = appendRecordLine(calls, lineOfCall(calls, j), ao);
    if (!added.ok()) return added.error();
    return okStatus();
}

namespace {
// MG-4803: the group of the answers that were not kept (wording: specs/4803-mg-4803-paid-answer-kept/contracts/).
std::string answersNotKeptText(const OpenCallsRead& read) {
    std::string text = read.newSongs ? "These requests were made in the New song with AI window for a song that had no folder then. They were answered, but there is"
                                     : "These requests for this song were answered, but there is";
    text += " no record that the answer was kept: the studio may have stopped before that, or the record could not be written. ";
    text += read.newSongs ? "Look first in your recent songs, in a file that you saved, and in a New song with AI window that is still open."
                          : "Look first in this song's candidates and draft lines, in a file that you saved, and in an AI window that is still open.";
    text += " If the answer is in none of them, its text is lost; an encrypted copy in the song's transcripts can't be shown by the studio."
            " The studio did not send them again and will not send them again by itself."
            " They are listed only this once.\n";
    for (std::size_t i = 0; i < read.answersNotKept.size() && i < kAnswersListed; ++i) {
        const AnswerNotKept& a = read.answersNotKept[i];
        text += "\n" + utcMinute(a.at) + " - " + a.model + " (key " + a.keyLabel + ")" + (a.costMicros ? ", cost " + usd(*a.costMicros) : ", cost unknown") +
                (a.mock ? ", mock, never charged" : "");
    }
    if (read.answersNotKept.size() > kAnswersListed) text += "\nand " + std::to_string(read.answersNotKept.size() - kAnswersListed) + " more answers, named the next time";
    if (read.newSongs) {  // no song leads to them, so the notice says where they are
        const auto where = read.folder.u8string();
        text += "\n\nThe record of these requests, without their text, is in " + std::string(where.begin(), where.end()) + ".";
        if (std::any_of(read.answersNotKept.begin(), read.answersNotKept.end(), [](const AnswerNotKept& a) { return !a.mock; }))
            text += " Your Claude account shows what they cost.";
        if (const std::string more = unreadableNewSongRecordsText(read); !more.empty()) text += "\n\n" + more;
    }
    return text;
}
}  // namespace

std::string unreadableNewSongRecordsText(const OpenCallsRead& read) {
    if (read.unreadableRecords == 0) return {};
    return std::to_string(read.unreadableRecords) + (read.unreadableRecords == 1 ? " record" : " records") +
           " of Claude API requests can't be read in full, so an answer for a new song that was not kept may be missing here. Check your Claude account.";
}

namespace {
// "Line 4 of this song's record of Claude API requests " or "Lines 1, 2 and 3 of ...": the first five by number.
std::string whichLines(const std::vector<std::size_t>& lines) {
    constexpr std::size_t kNamed = 5;
    const std::size_t named = std::min(lines.size(), kNamed);
    std::string which = std::to_string(lines[0]);
    for (std::size_t i = 1; i < named; ++i) which += (i + 1 == lines.size() ? " and " : ", ") + std::to_string(lines[i]);
    if (lines.size() > kNamed) which += " and " + std::to_string(lines.size() - kNamed) + " more";
    return (lines.size() == 1 ? "Line " : "Lines ") + which + " of this song's record of Claude API requests ";
}
}  // namespace

std::string damagedLinesText(const std::vector<std::size_t>& lines) {
    if (lines.empty()) return {};
    return whichLines(lines) + (lines.size() == 1 ? "is damaged." : "are damaged.") +
           " Requests may be missing here. Check your Claude account before you send anything again.";
}

std::string newerLinesText(const std::vector<std::size_t>& lines) {
    if (lines.empty()) return {};
    return whichLines(lines) + (lines.size() == 1 ? "was" : "were") + " written by a newer version of the studio. This version can't show " +
           (lines.size() == 1 ? "it" : "them") + "; open the song in the newer version to see the whole record.";
}

std::string reopenNoticeText(const OpenCallsRead& read) {
    const bool open = !read.calls.empty() || !read.damagedLines.empty() || !read.newerLines.empty() || !read.missingRecord.empty() || read.folderUnreadable;
    if (!open && read.answersNotKept.empty()) return {};
    // Wording: specs/4716-mg-4716-open-paid-calls-shown-on-reopen/contracts/reopen-notice-and-journals.md (the held group is
    // owner wording, OD-2; the other groups, "sent again by you" and "mock, never charged" are lead wording for the owner).
    // Ruling 329: one title for every open call. MG-4803: without one the title names the answers, also beside a damaged or newer line.
    std::string text = read.calls.empty() && !read.answersNotKept.empty() ? "Claude API answers with no record that they were kept" : "Claude API requests whose record wasn't closed";
    if (read.newSongs && !read.calls.empty())
        text += "\n\nThese requests were made in the New song with AI window for a song that had no folder then, and their record was not closed."
                " If another studio window is open, they may still be running there.";
    // RECHECK c 4: every group with calls is named; the 20 listed lines go to the newest calls, newest first in each group,
    // and a group says how many older ones it has.
    constexpr std::size_t kListed = 20;
    std::vector<const OpenCall*> newest;
    for (const OpenCall& c : read.calls) newest.push_back(&c);
    const auto newerFirst = [](const OpenCall* a, const OpenCall* b) { return a->at != b->at ? a->at > b->at : a->call > b->call; };
    std::stable_sort(newest.begin(), newest.end(), newerFirst);
    if (newest.size() > kListed) newest.resize(kListed);
    const std::set<const OpenCall*> listedCalls(newest.begin(), newest.end());
    for (const OpenCallGroup g : {OpenCallGroup::Held, OpenCallGroup::NoKnownOutcome, OpenCallGroup::NotInRecord, OpenCallGroup::EntryDamaged, OpenCallGroup::RecordUnreadable,
                                  OpenCallGroup::Booked, OpenCallGroup::NoCharge}) {
        std::vector<const OpenCall*> in;
        bool real = false;
        for (const OpenCall& c : read.calls)
            if (c.group == g) in.push_back(&c), real = real || !c.mock;
        if (in.empty()) continue;
        std::stable_sort(in.begin(), in.end(), newerFirst);  // newest first
        const std::string charged = real ? " They may have been charged." : "";
        const std::string notAgain = " The studio did not send them again and will not send them again by itself.";
        const std::string counts = " Their reserved amount still counts against your cost limit." + notAgain;
        const bool holds = g == OpenCallGroup::Held || g == OpenCallGroup::NoKnownOutcome;
        switch (g) {
            case OpenCallGroup::Held:
                // Ruling 377: true in every window (stopped with the studio, or still running in another window); no flag.
                // MG-4803: for new songs the first sentence stands above the groups.
                text += read.newSongs ? "\n\n" + (real ? charged.substr(1) + counts : counts.substr(1))
                                      : "\n\nThese requests for this song were started, and nothing shows how they ended. "
                                            "The studio may have stopped while they were being sent, or they may still be running in another window." + charged + counts;
                break;
            case OpenCallGroup::NotInRecord:
                text += "\n\nThese requests are not in the spending record." + charged +
                        " The spending record has no entry of their own for them, so their cost may not count against your cost limit." + notAgain;  // RECHECK c 2
                break;
            case OpenCallGroup::EntryDamaged:
                text += "\n\nThese requests' entries in the spending record can't be read." + charged + " An amount may still count against your cost limit." + notAgain;
                break;
            case OpenCallGroup::RecordUnreadable: {
                // RECHECK small 2: the file is named, and only the AI verbs' Claude API sends stop (other ways don't read it).
                std::set<std::string> files;
                for (const OpenCall* c : in)
                    if (!c->journalFile.empty()) files.insert(c->journalFile);
                std::string named;
                for (const std::string& f : files) named += (named.empty() ? " (" : ", ") + f;
                if (!named.empty()) named += ")";
                text += "\n\nThe spending record" + named + " can't be read. No request is sent through the Claude API from the AI verbs until it can." +
                        charged + notAgain;
                break;
            }
            case OpenCallGroup::NoKnownOutcome:
                text += "\n\nThese requests ended with no known outcome, and their record was not closed." + charged +
                        " Their reserved amount still counts against your cost limit. The studio did not send them again and will not send them again by itself.";
                break;
            case OpenCallGroup::Booked: text += "\n\nThese requests were answered and booked, but their record was not closed. No amount is held for them."; break;
            case OpenCallGroup::NoCharge: text += "\n\nThese requests ended without a charge, but their record was not closed. No amount is held for them."; break;
        }
        text += "\n";
        std::size_t older = 0;
        for (const OpenCall* c : in) {
            if (listedCalls.count(c) == 0) {
                ++older;
                continue;
            }
            text += "\n" + utcMinute(c->at) + " - " + c->model + " (key " + c->keyLabel + ")";
            if (holds) text += c->worstMicros >= 0 ? ", reserved " + usd(c->worstMicros) : std::string(", reserved amount unknown");
            if (c->resentAt >= 0) text += ", sent again by you " + utcMinute(c->resentAt);
            if (c->mock) text += ", mock, never charged";
        }
        if (older > 0) text += "\nand " + std::to_string(older) + (older == 1 ? " older one" : " older ones");
    }
    if (!read.answersNotKept.empty()) text += "\n\n" + answersNotKeptText(read);
    std::string tail;
    const auto add = [&tail](const std::string& t) { tail += (tail.empty() ? "" : "\n") + t; };
    if (!read.damagedLines.empty()) add(damagedLinesText(read.damagedLines));  // MG-4776
    if (!read.newerLines.empty()) add(newerLinesText(read.newerLines));
    if (!read.missingRecord.empty()) add(missingRecordText(read.missingRecord, read.missingRecordCostUnreadable));
    if (read.folderUnreadable) add("The record of earlier Claude API requests can't be read.");
    if (!tail.empty()) text += "\n\n" + tail;
    return text;
}

std::size_t unknownOutcomeCount(const OpenCallsRead& read) {
    return static_cast<std::size_t>(std::count_if(read.calls.begin(), read.calls.end(), [](const OpenCall& c) {
        return c.group == OpenCallGroup::Held || c.group == OpenCallGroup::NoKnownOutcome || c.group == OpenCallGroup::NotInRecord || c.group == OpenCallGroup::EntryDamaged ||
               c.group == OpenCallGroup::RecordUnreadable;
    }));
}

std::optional<fs::path> journalPathFor(const fs::path& folder, const Json& openLine) {
    const Json& journal = openLine["journal"];
    if (journal.isNull()) return folder / "budget-journal.jsonl";  // written before MG-4716: the shared journal
    if (!journal.isString() || journal.asString() != "project") return std::nullopt;
    const std::string project = openLine["project"].asString();
    if (project.size() != 16 || project.find_first_not_of("0123456789abcdef") != std::string::npos) return std::nullopt;
    return folder / "projects" / project / "budget-journal.jsonl";
}

Result<std::shared_ptr<ApiVerbRoute>> ApiVerbRoute::create(std::shared_ptr<ModelProvider> provider, Options o) {
    if (!provider) return bad("route.api.no_provider", "no Claude API provider is connected");
    if (std::find(o.chainLayers.begin(), o.chainLayers.end(), "key_ring") != o.chainLayers.end())
        return bad("route.api.key_ring", "the provider chain holds a multi-key ring that can roll over to another key; the API route needs one pinned key");
    if (o.model.empty()) return bad("route.api.no_model", "no Claude model is selected");
    if (o.capMicros <= 0) return bad("route.api.no_cap", "no cost limit is set; set one in the Provider Studio before sending through the Claude API");
    if (o.keyLabel.empty()) o.keyLabel = "studio";
    if (o.sheet.empty()) o.sheet = kDefaultSheet;
    return std::shared_ptr<ApiVerbRoute>(new ApiVerbRoute(std::move(provider), std::move(o)));
}

std::string ApiVerbRoute::armLabel() const { return apiroute::armLabel("api", o_.sheet, o_.model); }

std::optional<ProviderFailure> ApiVerbRoute::refusalBeforeSend(const std::string& text) const {
    return provider_->refusalBeforeSend(requestFor(o_, text, {}));  // only measured here, never sent
}

Result<Preview> ApiVerbRoute::preview(const std::string& text) const {
    if (const auto refusal = refusalBeforeSend(text)) return bad(refusal->code, refusal->message);  // MG-4314
    const StructuredRequest req = requestFor(o_, text, {});  // only measured here, never sent
    TokenUsage worst;
    worst.inputTokens = estimateInputTokensUpperBound(req);
    worst.outputTokens = o_.maxOutputTokens;
    worst.reported = true;
    const CostEstimate c = estimateCost(worst, o_.prices, o_.model);
    const std::int64_t micros = c.known ? ceilMicros(c.amount) : -1;
    if (micros < 0) return bad("route.api.unpriced", "the model " + o_.model + " has no complete price, so the worst case cannot be reserved; nothing was sent");
    return Preview{o_.model, o_.keyLabel, armLabel(), micros, o_.capMicros};
}

namespace {
constexpr const char* kSongFile = "song.json";  // MG-4776: the title, so that a message about this folder can name the song
std::string songTitleIn(const fs::path& project) {
    if (auto text = platform::readLimited(project / kSongFile, 1u << 20); text.ok())
        if (auto j = Json::parse(text.value()); j.ok() && j.value().isObject()) return j.value()["title"].asString();
    return {};
}
// MG-4776: the refusal names the song and the file and gives the person a way on.
std::string unreadableRecordText(const fs::path& project, bool own, const std::string& code) {
    const std::string title = songTitleIn(project), named = title.empty() ? std::string() : "\"" + title + "\"";
    const std::string which = own ? "this song" + (named.empty() ? named : " (" + named + ")") : named.empty() ? "another song (its name isn't recorded)" : "the song " + named;
    return "the record of Claude API requests of " + which + " can't be read (" + code + "), so earlier requests can't be checked; nothing was sent. The file is " +
           pathToUtf8(project / "calls.jsonl") +
           ". Close other programs that use it, or put it back from a backup, and try again. If it stays unreadable, look in your Claude account for "
           "requests of that song, then move the file to another folder and put an empty file with the same name in its place: the studio can send again, "
           "and it no longer lists that song's earlier requests.";
}
}  // namespace

fs::path ApiVerbRoute::projectDir(const std::string& projectId) const { return o_.folder / "projects" / projectKey(projectId); }

bool ApiVerbRoute::consentCovers(const std::string& projectId) const {
    std::ifstream in(projectDir(projectId) / "consent.json", std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j.ok() || !j.value().isObject()) return false;
    const Json& c = j.value();
    return c["schema"].asString() == kConsentSchema && c["model"].asString() == o_.model && c["cap_micros"].asInt(-1) == o_.capMicros &&
           c["key_label"].asString() == o_.keyLabel && c["wording_sha256"].asString() == wordingOf(o_);
}

Status ApiVerbRoute::grantConsent(const std::string& projectId) {
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    Json c = Json::object();
    c["schema"] = kConsentSchema;
    c["model"] = o_.model;
    c["cap_micros"] = Json(o_.capMicros);
    c["key_label"] = o_.keyLabel;
    c["wording_sha256"] = wordingOf(o_);
    c["at"] = Json(nowMs());
    return writeTextAtomic((projectDir(projectId) / "consent.json").string(), c.dump() + "\n", false);
}

void noteSongTitle(const fs::path& folder, const std::string& projectId, const std::string& title) {
    std::error_code ec;
    const fs::path projects = folder / "projects", own = projects / projectKey(projectId);
    if (fs::is_directory(projects, ec))  // a title goes with its record: the person deleted or moved that record
        for (const auto& e : fs::directory_iterator(projects, ec)) {
            std::error_code missing;
            if (e.path() != own && !fs::exists(e.path() / "calls.jsonl", missing) && !missing) fs::remove(e.path() / kSongFile, missing);
        }
    RedactionReport found;
    (void)secretscan::redactPatterns(title, found);
    if (title.empty() || found.secrets > 0) return forgetSongTitle(folder, projectId);  // looks like an access key: never written
    if (songTitleIn(own) == title) return;
    fs::create_directories(own, ec);
    const Json j(JsonObject{{"schema", Json("mg.studio_api_song/1")}, {"title", Json(title)}});
    (void)writeTextAtomic((own / kSongFile).string(), j.dump() + "\n", false);  // without it the message names the file only
}

void forgetSongTitle(const fs::path& folder, const std::string& projectId) {
    std::error_code ec;
    fs::remove(folder / "projects" / projectKey(projectId) / kSongFile, ec);
}

Result<std::int64_t> ApiVerbRoute::nextCallNumber(const std::string& projectId) const {
    std::int64_t n = 0;
    std::error_code ec;
    const fs::path projects = o_.folder / "projects";
    if (fs::is_directory(projects, ec))
        for (const auto& e : fs::directory_iterator(projects, ec))
            if (const auto log = readCalls(e.path() / "calls.jsonl"); !log.ok()) {
                // MG-4776, ruling 294: a record that can't be read may hold any request, so it is never taken for an empty one.
                return Result<std::int64_t>::fail("route.api.record_unreadable",
                                                  unreadableRecordText(e.path(), e.path().filename() == projectKey(projectId), log.error().code));
            } else {
                for (const auto& rec : log.value().records) n = std::max(n, rec.json["call"].asInt());
                for (const auto* lines : {&log.value().damaged, &log.value().newer})  // MG-4776
                    for (const auto& line : *lines) n = std::max(n, callNumberIn(line.text));
            }
    return n + 1;
}

bool ApiVerbRoute::stopped() const {
    std::lock_guard<std::mutex> l(m_);
    return stopped_;
}
std::string ApiVerbRoute::stopReason() const {
    std::lock_guard<std::mutex> l(m_);
    return stopReason_;
}

void ApiVerbRoute::cancel() {
    cancelled_ = true;
    provider_->cancel();
}

void ApiVerbRoute::retire(std::string why) {
    {
        std::lock_guard<std::mutex> l(m_);
        if (retiredWhy_.empty()) retiredWhy_ = std::move(why);
        retiredStop_ = true;  // merge note "Meaning" 1: only retire() stops the running call; refuseNewSends() doesn't
    }
    refuseNewSends();
    cancel();
}

void ApiVerbRoute::refuseNewSends() {
    std::lock_guard<std::mutex> l(m_);
    retired_ = true;
}

bool ApiVerbRoute::retired() const {
    std::lock_guard<std::mutex> l(m_);
    return retired_;
}

SendOutcome ApiVerbRoute::send(const std::string& projectId, const std::string& text, const SongContent& content, bool songInMemory) {
    return sendImpl(projectId, text, content, nullptr, songInMemory);
}

SendOutcome ApiVerbRoute::resend(const std::string& projectId, const std::string& callId, const std::string& resendKey,
                                 const std::string& text, const SongContent& content) {
    const Resend r{callId, resendKey};
    return sendImpl(projectId, text, content, &r, false);
}

namespace {
// MG-1364: a fresh resend key; it only links a person's resend to the open line, it is never sent to a provider.
std::string newResendKey() {
    std::random_device rd;
    std::string seed = std::to_string(nowMs());
    for (int i = 0; i < 8; ++i) seed += "|" + std::to_string(rd());
    return sha256Hex(seed).substr(0, 32);
}
// MG-1364: the refusal of a resend of callId with key, read from the song's calls.jsonl; nothing when it may go.
std::optional<std::pair<std::string, std::string>> resendRefusal(const fs::path& calls, const std::string& callId, const std::string& key) {
    std::optional<Json> open;
    bool closed = false, used = false;
    std::size_t openAt = 0;
    const auto log = readCalls(calls);
    if (!log.ok())
        return std::make_pair(std::string("route.api.resend_record_damaged"),
                              "this song's record of Claude API requests can't be read, so call " + callId + " can't be checked; nothing was sent");
    for (const auto& [line, j] : log.value().records) {
        const std::string ev = j["event"].asString();
        if (ev == "open" && j["id"].asString() == callId) open = j, openAt = line;
        else if ((ev == "close" || ev == "answer") && j["id"].asString() == callId) closed = true;  // an answer line: it arrived
        else if (ev == "resend" && j["resend_of"].asString() == callId) used = true;
    }
    // MG-4776: a damaged line after the call's open line may be its answer or an earlier resend; when no open line is found, it
    // may be that one. A damaged line before the open line can't be about this call. A newer version's line counts the same way.
    const auto after = [&](const std::vector<RecordLine>& lines) {
        const auto l = std::find_if(lines.begin(), lines.end(), [&](const RecordLine& d) { return d.number > openAt; });
        return l == lines.end() ? std::size_t{0} : l->number;
    };
    const std::size_t damaged = after(log.value().damaged), newer = after(log.value().newer);
    const auto unknownRefusal = [&] {
        return std::make_pair(std::string(damaged ? "route.api.resend_record_damaged" : "route.api.resend_record_newer"),
                              "line " + std::to_string(damaged ? damaged : newer) + " of this song's record of Claude API requests " +
                                  (damaged ? "is damaged" : "was written by a newer version of the studio") + ", so call " + callId +
                                  " may have been answered or sent again already; check your Claude account; nothing was sent");
    };
    if (!open && !closed && (damaged || newer)) return unknownRefusal();
    if (open && !closed) {  // MG-4803 FR-007: booked in its cost record, so it was answered and paid, though no line says so
        OpenCallsRead own;
        const fs::path project = calls.parent_path();
        addOpenCalls(own, project.parent_path().parent_path(), project.filename().string(), {{(*open)["call"].asInt(), *open}}, {}, {});
        closed = !own.answersNotKept.empty() || (!own.calls.empty() && own.calls.front().group == OpenCallGroup::Booked);
    }
    if (!open || closed)
        return std::make_pair(std::string("route.api.resend_not_uncertain"),
                              "call " + callId + " is not an uncertain call of this song (no open record, or it was answered); nothing was sent");
    const Json& o = *open;
    if (key.empty() || !o["resend_key"].isString() || o["resend_key"].asString() != key)
        return std::make_pair(std::string("route.api.resend_no_key"),
                              "a resend of " + callId + " needs the resend key saved with its record; nothing was sent");
    if (used)
        return std::make_pair(std::string("route.api.resend_used"), "call " + callId + " was already resent once with its key; nothing was sent");
    if (damaged || newer) return unknownRefusal();
    return std::nullopt;
}
}  // namespace

SendOutcome ApiVerbRoute::sendImpl(const std::string& projectId, const std::string& text, const SongContent& content, const Resend* resend, bool songInMemory) {
    SendOutcome out;
    out.outcome = "refused";
    auto refuse = [&](const std::string& code, const std::string& message) {
        out.failureCode = code;
        out.failureText = message;
        return out;
    };
    {
        std::lock_guard<std::mutex> l(m_);
        if (retired_)
            return refuse("route.api.retired",
                          "the AI settings changed after this Claude API route was made; nothing was sent; prepare the change again");
        if (stopped_) return refuse("route.api.stopped", "the Claude API route stopped after a spend refusal (" + stopReason_ + "); nothing was sent");
        if (busy_) return refuse("route.api.busy", "another send of the Claude API route is running; nothing was sent");
        busy_ = true;
    }
    struct Release {
        ApiVerbRoute* r;
        ~Release() {
            std::lock_guard<std::mutex> l(r->m_);
            r->busy_ = false;
        }
    } release{this};
    cancelled_ = false;
    provider_->resetCancel();
    // MG-4105: retired between the check above and the reset (its cancel was just cleared): still nothing was sent.
    if (retired())
        return refuse("route.api.retired",
                      "the AI settings changed after this Claude API route was made; nothing was sent; prepare the change again");
    // MG-1364: the resend checks read the record while this route is busy, so two resends of one key cannot both pass.
    const fs::path calls = projectDir(projectId) / "calls.jsonl";
    if (const int m = recordMissing(projectDir(projectId)); m != 0) return refuse("route.api.record_missing", missingRecordText(pathToUtf8(calls), m == 2));
    if (resend)
        if (const auto no = resendRefusal(calls, resend->callId, resend->key)) return refuse(no->first, no->second);

    if (const auto no = privateRefusal(content)) return refuse(no->code, no->message);  // MG-4338
    if (const auto no = privateTextRefusal({text})) return refuse(no->code, no->message);
    // MG-4314: a text that is too long is refused before the consent, the reservation and the call record.
    if (const auto refusal = refusalBeforeSend(text)) return refuse(refusal->code, refusal->message);
    if (!consentCovers(projectId))
        return refuse("route.api.consent_required", "the Claude API is not allowed for this song with model " + o_.model + " and this cap; nothing was sent");
    auto pv = preview(text);
    if (!pv.ok()) return refuse(pv.error().code, pv.error().message);

    // The budget reservation (MG-1079): header caps are wide; the current cap applies through potCapMicros.
    // MG-4716: each project books in its own journal; the shared journal of earlier versions is only read. The cost limit stays
    // studio-wide (OD-1): under one named lock, what every other journal holds and spent is taken off the cap first.
    JournalHeader h;
    h.globalCapMicros = INT64_C(1000000000000000);
    h.pots[kPot] = INT64_C(1000000000000000);
    std::optional<platform::NamedProcessLock> limitLock;
    limitLock.emplace(limitLockName(o_.folder));
    for (const auto end = std::chrono::steady_clock::now() + o_.limitLockWait; !limitLock->acquire(false);) {
        if (limitLock->createFailed() || std::chrono::steady_clock::now() >= end)
            return refuse("journal.lock_timeout", "the studio's cost limit lock was not free in time (another studio window may be sending); nothing was sent");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::vector<fs::path> others{o_.folder / "budget-journal.jsonl"};
    {
        // A projects folder that cannot be listed never counts the other journals as zero (FR-008, converge T025).
        const auto unlisted = [&] {
            return refuse("route.api.limit_unreadable", "the folder of the other songs' budget journals cannot be read, so the cost limit cannot be checked; nothing was sent");
        };
        std::error_code le;
        fs::directory_iterator it(o_.folder / "projects", le);
        if (le) return unlisted();
        for (; it != fs::directory_iterator(); it.increment(le)) {
            if (it->path().filename() != projectKey(projectId)) others.push_back(it->path() / "budget-journal.jsonl");
        }
        if (le) return unlisted();
    }
    std::int64_t spentElsewhere = 0;
    for (const auto& path : others) {
        // Ruling 329 (G-code 3): a failed existence check is unreadable, never zero (the seam stands in for one on Windows).
        auto t = o_.journalExistsErrorForTest && o_.journalExistsErrorForTest(path)
                     ? Result<JournalReadOut>::fail("journal.unreadable", "the existence of '" + path.generic_string() + "' could not be checked")
                     : BudgetJournal::readTotalsNoWrite(path);
        if (!t.ok() && t.error().code == "journal.not_found") continue;  // a journal not made yet counts as zero
        if (!t.ok())
            return refuse("route.api.limit_unreadable", "the budget journal of " + path.parent_path().filename().generic_string() + " cannot be read (" +
                                                            t.error().code + "), so the cost limit cannot be checked; nothing was sent");
        // FR-008: settled + held + reserved is the journal's own kappa(S + H) + R only because the route's header has kappa 1
        // (h above, JournalHeader's default). A journal with another kappa is not summed as if it had 1: refused.
        {
            std::ifstream in(path, std::ios::binary);
            std::stringstream bytes;
            if (in) bytes << in.rdbuf();
            auto details = journalRequestDetails(bytes.str());
            if (!in || !details.ok() || details.value().header.kappa.num != details.value().header.kappa.den)
                return refuse("route.api.limit_unreadable", "the budget journal of " + path.parent_path().filename().generic_string() +
                                                                " is not one the studio's cost limit can count; nothing was sent");
        }
        const JournalTotals& g = t.value().global;
        for (const std::int64_t part : {g.settled, g.held, g.reserved}) {
            if (part < 0 || part > INT64_C(4000000000000000000) - spentElsewhere)
                return refuse("route.api.limit_unreadable", "the budget journals hold more than can be counted; nothing was sent");
            spentElsewhere += part;
        }
    }
    // A request that cannot fit the room left by the other journals is refused before this project's journal is made.
    if (pv.value().worstMicros > std::max<std::int64_t>(0, o_.capMicros - spentElsewhere))
        return refuse("journal.over_pot", "this request does not fit the cost limit left by the other songs' budget journals; nothing was sent");
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    auto journal = BudgetJournal::openOrCreate(projectDir(projectId) / "budget-journal.jsonl", h);
    if (!journal.ok()) return refuse(journal.error().code, journal.error().message);
    BudgetJournal j = std::move(journal).take();
    PriceStamp stamp;
    stamp.tableDate = "studio";
    stamp.tableSha256 = sha256Hex(o_.model + "|" + o_.keyLabel);
    const auto number = nextCallNumber(projectId);
    if (!number.ok()) return refuse(number.error().code, number.error().message);
    const std::int64_t call = number.value();
    const std::string id = "api-call-" + std::to_string(call);
    const std::int64_t room = std::max<std::int64_t>(0, o_.capMicros - spentElsewhere);
    // Ruling 367: the record is there before the first reservation, so that a stop between the two never looks like a missing record.
    if (std::error_code there; !fs::exists(calls, there))
        if (there || !platform::saveAtomic(calls, "").ok())
            return refuse("route.api.record_unwritable", "the call record could not be made; nothing was sent");
    if (o_.afterLimitSumForTest) o_.afterLimitSumForTest();  // test seam: the lock is still held here
    auto reservation = j.reserveAndDispatch(kPot, pv.value().worstMicros, stamp, room, id);
    if (!reservation.ok()) return refuse(reservation.error().code, reservation.error().message);
    if (o_.afterReservationForTest) o_.afterReservationForTest();  // test seam: stored, the lock still held
    // MG-1364: the resend line is durable before the new call's open line; a second resend of the key is refused from it.
    if (resend) {
        Json rl = Json::object();
        rl["schema"] = kCallSchema;
        rl["event"] = "resend";
        rl["resend_of"] = resend->callId;
        rl["call"] = Json(call);
        rl["id"] = id;
        rl["at"] = Json(nowMs());
        // MG-4776: checked again under the record's lock; another window may have used the key since the check above.
        auto s = appendRecordLine(calls, [&]() -> Result<std::string> {
            if (const auto no = resendRefusal(calls, resend->callId, resend->key)) return bad(no->first, no->second);
            return rl.dump();
        });
        if (!s.ok()) {
            (void)j.settle(reservation.value(), SettleOutcome::NotSent);
            if (s.error().code.rfind("route.api.", 0) == 0) return refuse(s.error().code, s.error().message);
            return refuse("route.api.record_unwritable", "the resend record could not be written (" + s.error().code + "); nothing was sent");
        }
    }
    // The open (uncertain) record, flushed before the send (FR-003, FR-009).
    Json open = Json::object();
    open["schema"] = kCallSchema;
    open["event"] = "open";
    open["call"] = Json(call);
    open["id"] = id;
    open["route"] = "api";
    open["arm"] = armLabel();
    open["sheet"] = o_.sheet;
    open["model"] = o_.model;
    open["key_label"] = o_.keyLabel;
    open["mock"] = provider_->isMock();
    open["project"] = projectKey(projectId);
    open["request_sha256"] = sha256Hex(text);
    open["resend_key"] = newResendKey();  // MG-1364
    if (resend) open["resend_of"] = resend->callId;
    open["answers_recorded"] = true;  // MG-4803: this version writes an answer line once the answer was kept
    if (songInMemory) open["unsaved_song"] = true;  // MG-4803: no song will ever open with this project id
    open["reservation"] = reservation.value();
    open["worst_micros"] = Json(pv.value().worstMicros);
    open["journal"] = "project";  // MG-4716: the reservation is in this project's journal (no field: the shared journal)
    open["at"] = Json(nowMs());
    if (auto s = appendRecordLine(calls, open.dump()); !s.ok()) {  // MG-4776: on a fresh line after a cut-off one
        (void)j.settle(reservation.value(), SettleOutcome::NotSent);
        return refuse("route.api.record_unwritable", "the call record could not be written (" + s.error().code + "); nothing was sent");
    }

    // J4716b N2: the send never holds the limit lock. MG-4776: it is held until the open line is written, so that another window
    // counts the reservation and never takes the same call number.
    limitLock.reset();

    out.callRecordId = id;
    out.providerCalled = true;
    const StructuredResponse r = provider_->send(requestFor(o_, text, content));  // exactly one call; never repeated here
    out.recordedExchange = r.recordedExchange;
    out.usage = r.usage;
    // MG-4260: also what came with a failure, before a cancel, or in a reply that the chain refused. Shown, never recorded.
    out.reply = r.text.empty() ? r.refusedText : r.text;
    SettleOutcome settle = SettleOutcome::Uncertain;
    std::int64_t charge = 0;
    if (r.usage.reported) {
        const CostEstimate c = estimateCost(r.usage, o_.prices, o_.model);
        if (c.known && ceilMicros(c.amount) >= 0) out.costMicros = ceilMicros(c.amount);
    }
    // MG-4227: the studio retires this route when the settings change (Offline, for example), and that cancels the call too. An
    // answer that was complete all the same is paid for and kept, and a stop by the network mode keeps its own words. The person's
    // own Cancel, and any other cancelled call, ends as cancelled.
    // Merge with MG-4260: refuseNewSends() (a changed cap, say) marks the route retired too, but lets the call go on; the
    // person's Cancel after it is still a Cancel, so only a stop by retire() is asked here.
    bool stoppedBySettings = false;
    {
        std::lock_guard<std::mutex> l(m_);
        stoppedBySettings = retiredStop_;
    }
    const bool endsCancelled = cancelled_ && (!stoppedBySettings || (!r.ok && r.failure.kind == FailureKind::Cancelled));
    if (endsCancelled) {
        out.cancelled = true;
        out.outcome = "cancelled";
        out.failureCode = "route.api.cancelled";
        {
            std::lock_guard<std::mutex> l(m_);
            if (!retiredWhy_.empty()) {  // MG-4260: stopped by a setting, not by the person
                out.failureCode = "route.api.stopped_by_settings";
                out.failureText = retiredWhy_;
            }
        }
        settle = SettleOutcome::Uncertain;  // it may have reached the provider: held, never resent
    } else if (r.ok && r.stopReason == StopReason::MaxTokens) {
        // MG-4048 x MG-4131: a reply cut at the output limit was received and paid for, but it is not used (the words of
        // MG-4205); the call record keeps its code, usage and served model, and nothing is sent again.
        out.outcome = "failed";
        out.failureCode = "route.api.reply_cut_off";
        out.failureText = "the AI reply was cut at the output limit and was not used; nothing was sent again";
        if (out.costMicros) {
            settle = SettleOutcome::Charged;
            charge = *out.costMicros;
        }
    } else if (r.ok) {
        out.ok = true;
        out.outcome = "ok";
        if (out.costMicros) {
            settle = SettleOutcome::Charged;
            charge = *out.costMicros;
        }
    } else {
        out.failureCode = r.failure.code.empty() ? std::string("ai.provider.failed") : r.failure.code;
        out.failureText = r.failure.message;
        settle = settleFor(r.failure);
        // MG-4131: a reply the chain refused after it arrived (response.*, provider.malformed) was paid for: booked as
        // charged when its cost is known, not as uncertain.
        if ((out.failureCode.rfind("response.", 0) == 0 || out.failureCode == "provider.malformed") && out.costMicros) {
            settle = SettleOutcome::Charged;
            charge = *out.costMicros;
        }
        // MG-4260 FR-032 (converge T065): a setting retired the route with its reason (Offline, Local only, a host taken off
        // the list), and the call then ended as a failure of its own, for example MG-4227's watch aborting it
        // (net.uncertain_delivery): the window names the setting, with the transport's words after it. Booked as before.
        std::string why;
        if (stoppedBySettings && settle != SettleOutcome::SpendRefused) {
            std::lock_guard<std::mutex> l(m_);
            why = retiredWhy_;
        }
        if (!why.empty()) {
            out.cancelled = true;
            out.outcome = "cancelled";
            out.failureText = r.failure.message.empty() ? why : why + " (" + out.failureCode + ": " + r.failure.message + ")";
            out.failureCode = "route.api.stopped_by_settings";
        } else if (settle == SettleOutcome::SpendRefused) {
            out.outcome = "spend_refused";
            std::lock_guard<std::mutex> l(m_);
            stopped_ = true;
            stopReason_ = out.failureCode + " on " + id;
        } else {
            out.outcome = "failed";
        }
    }
    (void)j.settle(reservation.value(), settle, charge);

    Json close = Json::object();
    close["schema"] = kCallSchema;
    close["event"] = "close";
    close["call"] = Json(call);
    close["id"] = id;
    close["outcome"] = out.outcome;
    close["answer"] = out.reply.empty() ? "none" : "arrived";  // MG-4803: not yet kept; recordAnswer says so once it is
    close["code"] = out.failureCode;
    close["model_served"] = r.model;  // MG-3798: empty when the provider named none
    close["model_pinned"] = o_.model;
    close["usage_reported"] = r.usage.reported;
    close["input_tokens"] = Json(r.usage.inputTokens);
    close["output_tokens"] = Json(r.usage.outputTokens);
    close["cost_micros"] = out.costMicros ? Json(*out.costMicros) : Json();
    close["request_id"] = r.requestId;
    close["at"] = Json(nowMs());
    RecordAppendOptions ao;
    if (failNextClose_) {
        ao.append.failAt = platform::AppendFault::Open;
        failNextClose_ = false;
    }
    (void)appendRecordLine(calls, lineOfCall(calls, close), ao);  // a failed close stays open: reported as uncertain
    return out;
}

}  // namespace mg::ai::apiroute
