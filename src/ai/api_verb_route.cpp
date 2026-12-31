// MG-3655: the Claude API route for the AI verbs. See include/midigenesis/ai/api_verb_route.h.
#include "midigenesis/ai/api_verb_route.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <future>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <system_error>
#include <thread>
#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/ai/key_ring.h"  // MG-5240: keyRingCostWithoutUsage
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/workspace/consent_withdrawals.h"

namespace mg::ai::apiroute {
namespace fs = std::filesystem;

namespace {

Error bad(const std::string& code, const std::string& message) { return Error{code, message}; }

std::int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::int64_t recordTime(const Options& o) { return o.nowForTest ? o.nowForTest() : nowMs(); }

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

// MG-4833: a cost record is one budget journal: this song's, another song's, or the one that all songs shared before MG-4716.
struct CostRecord {
    fs::path file;
    std::string song;  // the project key; empty for the shared one
};
constexpr std::size_t kMaxRecordBytes = std::size_t{256} << 20;

// The records of every song and the shared one, `firstSong` first. `listed` is false when the songs' folder can't be listed.
std::vector<CostRecord> costRecords(const Options& o, const std::string& firstSong, bool& listed) {
    const fs::path projects = o.folder / "projects";
    std::vector<std::string> songs;
    std::error_code ec;
    fs::directory_iterator it(projects, ec), end;
    listed = !ec || ec == std::errc::no_such_file_or_directory;
    for (; !ec && it != end; it.increment(ec)) songs.push_back(pathToUtf8(it->path().filename()));
    if (ec && ec != std::errc::no_such_file_or_directory) listed = false;
    std::sort(songs.begin(), songs.end());
    std::vector<CostRecord> out;
    if (!firstSong.empty()) out.push_back({projects / firstSong / "budget-journal.jsonl", firstSong});
    for (const auto& s : songs)
        if (s != firstSong) out.push_back({projects / pathFromUtf8(s) / "budget-journal.jsonl", s});
    out.push_back({o.folder / "budget-journal.jsonl", {}});
    return out;
}

// What the call lists still say about the calls that a record booked.
struct KnownCalls {
    std::int64_t micros = 0;  // each call at its cost when that is known, else at its worst case
    int calls = 0;            // calls with a readable amount
    int unreadable = 0;       // calls without one
    bool listUnreadable = false;  // a list is there and can't be read at all
    struct Booked {
        std::string reservation, call;
        std::int64_t at = 0, micros = 0;
    };
    std::vector<Booked> booked;  // the calls that name their reservation: it was on the disk before the call's line was
    std::vector<std::pair<std::int64_t, std::int64_t>> dated;  // time and amount of each call with a readable amount
    bool any() const { return calls > 0 || unreadable > 0 || listUnreadable; }
};

// The number after "key": in a line that may be damaged; it counts only when it ends there.
std::optional<std::int64_t> numberIn(const std::string& line, const std::string& key) {
    const std::string k = "\"" + key + "\":";
    const auto at = line.find(k);
    if (at == std::string::npos) return std::nullopt;
    const std::size_t from = at + k.size();
    std::size_t to = from;
    while (to < line.size() && line[to] >= '0' && line[to] <= '9') ++to;
    if (to == from || to - from > 15 || to >= line.size() || (line[to] != ',' && line[to] != '}')) return std::nullopt;
    return std::stoll(line.substr(from, to - from));
}
std::string callIdIn(const std::string& line) {
    static const std::string kId = "\"id\":\"api-call-";
    const auto at = line.find(kId);
    if (at == std::string::npos) return {};
    const auto from = at + 6, to = line.find('"', from);
    return to == std::string::npos ? std::string() : line.substr(from, to - from);
}

// Adds the calls of one song that are booked in its own journal (`own`) or in the shared one.
void addCalls(const fs::path& songDir, bool own, KnownCalls& sum) {
    const guard::Look list = guard::look(songDir / "calls.jsonl", kMaxRecordBytes);
    if (!list.usable()) {
        sum.listUnreadable = true;
        return;
    }
    // A line that doesn't say where its call is booked belongs to the song's own journal as soon as the song has one.
    std::error_code ec;
    const bool unsureIsOwn = list.text.find("\"journal\":\"project\"") != std::string::npos || fs::exists(songDir / "budget-journal.jsonl", ec);
    struct Call {
        std::optional<std::int64_t> worst, cost;
        bool own = false;
        std::string reservation;
        std::int64_t at = 0;
    };
    std::map<std::string, Call> calls;
    std::size_t number = 0;
    for (std::size_t pos = 0; pos < list.text.size();) {
        const auto nl = list.text.find('\n', pos);
        if (nl == std::string::npos) break;  // cut off while it was written: an open line like that was never sent
        std::string line = list.text.substr(pos, nl - pos);
        pos = nl + 1;
        ++number;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto j = Json::parse(line);
        const bool whole = j.ok() && j.value().isObject() && j.value()["schema"].asString() == kCallSchema && !j.value()["event"].asString().empty();
        const std::string event = whole ? j.value()["event"].asString() : std::string();
        std::string id = whole ? j.value()["id"].asString() : callIdIn(line);
        const auto worst = numberIn(line, "worst_micros"), cost = numberIn(line, "cost_micros");
        if (whole && event != "open") {  // a close line gives the cost; the others name no amount
            if (auto c = calls.find(id); c != calls.end() && cost) c->second.cost = cost;
            else if (cost) calls[id] = Call{std::nullopt, cost, unsureIsOwn, {}, 0};
            continue;
        }
        if (id.empty()) id = "line " + std::to_string(number);
        const auto [c, added] = calls.try_emplace(id);
        if (added) c->second.own = unsureIsOwn;
        if (whole) {
            c->second.own = !j.value()["journal"].isNull();
            c->second.reservation = j.value()["reservation"].asString();
            c->second.at = j.value()["at"].asInt();
        }
        else c->second.at = numberIn(line, "at").value_or(0);
        if (worst) c->second.worst = worst;
        if (cost) c->second.cost = cost;
    }
    for (const auto& [id, c] : calls) {
        if (c.own != own) continue;
        const auto amount = c.cost ? c.cost : c.worst;
        if (!amount) ++sum.unreadable;
        else ++sum.calls, sum.micros += std::min(*amount, INT64_C(1000000000000)), sum.dated.emplace_back(c.at, std::min(*amount, INT64_C(1000000000000)));
        if (!c.reservation.empty()) sum.booked.push_back({c.reservation, id, c.at, std::min(amount.value_or(0), INT64_C(1000000000000))});
    }
}

KnownCalls callsOf(const Options& o, const CostRecord& record) {
    KnownCalls sum;
    if (!record.song.empty()) {
        addCalls(record.file.parent_path(), true, sum);
        return sum;
    }
    bool listed = true;
    for (const auto& r : costRecords(o, {}, listed))
        if (!r.song.empty()) {
            const bool before = sum.listUnreadable;
            addCalls(r.file.parent_path(), false, sum);
            // The list of a song that has its own record is no sign that the shared record of earlier versions was there. That is safe:
            // MG-4776 refuses every send while the list can't be read, and once it can be read its calls show it (MG-4833 FR-007).
            std::error_code ec;
            if (!before && fs::exists(r.file, ec)) sum.listUnreadable = false;
        }
    sum.listUnreadable = sum.listUnreadable || !listed;
    return sum;
}

// The last decision about a record, and the largest amount that a decision booked.
struct Decided {
    std::int64_t at = 0, micros = 0;
    bool readable = true;
    std::string reason;  // why they can't be read
};
Decided decidedAbout(const CostRecord& record) {
    Decided out;
    const guard::Look file = guard::look(guard::decisionsFile(record.file), kMaxRecordBytes);
    out.readable = file.usable();
    out.reason = file.reason;
    std::istringstream decisions(file.text);
    for (std::string line; std::getline(decisions, line);) {
        out.at = std::max(out.at, numberIn(line, "at").value_or(0));
        out.micros = std::max(out.micros, numberIn(line, "booked_micros").value_or(0));
    }
    return out;
}

// MG-5240: the time of a decision to start a new record: after every call that the record is started with, also when the computer's
// clock was set back since. A call that is made later is never dated before it (sendImpl). A number that is no time is left out.
std::int64_t decisionTime(const Options& o, const KnownCalls& calls, const Decided& earlier) {
    std::int64_t at = std::max(recordTime(o), earlier.at);
    const auto after = [&at](std::int64_t call) {
        if (call < INT64_C(999999999999999)) at = std::max(at, call + 1);
    };
    for (const auto& c : calls.booked) after(c.at);
    for (const auto& c : calls.dated) after(c.first);
    return at;
}

// Calls that the list names and the record doesn't hold: the record lost lines, or an older copy was put back.
struct MissingCalls {
    int calls = 0;
    std::int64_t micros = 0;
};
MissingCalls missingCalls(const KnownCalls& calls, const JournalLook& journal, std::int64_t decidedAt) {
    MissingCalls out;
    for (const auto& c : calls.booked) {
        if (c.at < decidedAt) continue;  // counted in what the record was started with
        const auto held = journal.booked.find(c.reservation);
        if (held != journal.booked.end() && (held->second.empty() || held->second == c.call)) continue;
        ++out.calls;
        out.micros += c.micros;
    }
    // A damaged line that names no reservation may be the one of such a call; its amount counts already.
    if (out.calls <= journal.unnamedLines) return {};
    return out;
}

std::string decisionsUnreadable(const CostRecord& record, const std::string& what, const std::string& reason) {
    return "The Claude API is not used: the decisions about " + what + ", " + pathToUtf8(guard::decisionsFile(record.file).make_preferred()) +
           ", can't be read (" + reason +
           "), so it is not known how much of the cost limit is left. Nothing was sent. Close other programs that may be using this file and try "
           "again, put back a copy of it, or move it to another folder (earlier costs may then count twice).";
}

// A missing record was there when a call is booked in it, or when a person already decided about it. A song that never sent
// anything has none, and neither has a folder that no earlier version used.
guard::Look lookAtCostRecord(const Options& o, const CostRecord& record, JournalLook* read = nullptr) {
    // Read before the record: a call that another window books in between is then in the record, not only in the list.
    const KnownCalls calls = callsOf(o, record);
    const Decided decided = decidedAbout(record);
    const auto usedBefore = [&] {
        std::error_code ec;
        // Copies of a damaged record lie beside it: its damaged lines, and the ones that a decision kept.
        for (const char* kept : {".quarantine", ".unreadable-1"})
            if (fs::exists(fs::path(record.file) += kept, ec) || ec) return true;
        return fs::exists(guard::decisionsFile(record.file), ec) || ec || calls.any();
    };
    // MG-4716 ruling 329: a failed existence check is unreadable, never zero (the seam stands in for one on Windows).
    if (o.journalExistsErrorForTest && o.journalExistsErrorForTest(record.file)) {
        guard::Look l;
        l.state = guard::State::Unreadable;
        l.reason = "it can't be opened";
        return l;
    }
    if (!decided.readable) {  // without them nobody knows what the record was started with
        guard::Look l;
        l.state = guard::State::Unreadable;
        l.reason = "the decisions about it, " + pathToUtf8(guard::decisionsFile(record.file).filename()) + ", can't be read";
        return l;
    }
    return guard::look(record.file, kMaxRecordBytes, usedBefore, [&](const std::string& text) -> std::string {
        const JournalLook l = lookAtJournal(text);
        if (read) *read = l;
        if (!l.problem.empty()) return l.problem;
        // MG-4716 FR-008: spent + held + reserved is what a journal counts only when its factor is 1.
        if (!l.kappaIsOne) return "it counts in a way that this version doesn't know";
        // What a record was started with never leaves it: with less than that, it is a copy from before the decision, or cut off.
        if (l.bookedMicros < decided.micros) return "it is damaged: it holds less than the last decision about it booked";
        const int missing = missingCalls(calls, l, decided.at).calls;
        return missing == 0 ? "" : missing == 1 ? "it is damaged: 1 recorded call is missing in it"
                                                : "it is damaged: " + std::to_string(missing) + " recorded calls are missing in it";
    });
}

// What a new record starts with: the calls that can still be read. The rest is named, never guessed.
struct StillKnown {
    std::int64_t micros = 0;
    std::string lost;  // "" when nothing is missing
};
StillKnown stillKnown(const Options& o, const CostRecord& record) {
    JournalLook journal;
    journal.counted = false;
    const guard::Look l = lookAtCostRecord(o, record, &journal);
    const KnownCalls calls = callsOf(o, record);
    StillKnown out;
    const Decided earlier = decidedAbout(record);
    const std::int64_t missing = journal.counted ? missingCalls(calls, journal, earlier.at).micros : 0;
    out.micros = std::max(journal.bookedMicros + std::min(missing, std::numeric_limits<std::int64_t>::max() - journal.bookedMicros), calls.micros);
    // An earlier decision says what was known then; it counts also when the program ended before the new record was there. The calls
    // after it come on top.
    std::int64_t decided = earlier.micros;
    if (decided > 0)
        for (const auto& [at, micros] : calls.dated)
            if (at >= earlier.at) decided += std::min(micros, std::numeric_limits<std::int64_t>::max() - decided);
    out.micros = std::max(out.micros, decided);
    // The call list alone is enough when it is whole, names as many calls as the record did and holds what an earlier decision booked.
    if (decided <= calls.micros && !calls.listUnreadable && calls.unreadable == 0 && calls.calls > 0 && calls.calls >= journal.requests + journal.unknownAmounts) return out;
    const int unreadable = std::max(calls.unreadable, journal.unknownAmounts);
    if (unreadable > 0)
        out.lost = unreadable == 1 ? "1 more call can't be read and no longer counts" : std::to_string(unreadable) + " more calls can't be read and no longer count";
    else if (calls.listUnreadable || (!journal.counted && l.state != guard::State::Never))
        out.lost = "what else was booked can't be read and no longer counts";
    if (!out.lost.empty()) out.lost += "; check the Claude account for it";
    return out;
}

JournalHeader journalHeader() {
    JournalHeader h;
    h.globalCapMicros = INT64_C(1000000000000000);
    h.pots[kPot] = INT64_C(1000000000000000);
    return h;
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

std::string usd(std::int64_t micros, const std::string& currency = "USD") {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::fixed << std::setprecision(4) << static_cast<double>(micros) / 1e6 << " " << currency;
    return s.str();
}

std::string currencyOf(const Options& o) {  // MG-4842
    const auto p = o.prices.find(o.model);
    return p && !p->currency.empty() ? p->currency : std::string("USD");
}

// MG-4437: the fingerprint of the question for this model, key and cost limit.
std::string wordingOf(const Options& o) { return sha256Hex(consentText(Preview{o.model, o.keyLabel, {}, 0, o.capMicros, {}, currencyOf(o)}, {})); }

fs::path consentPlaceOf(const fs::path& folder, const fs::path& given) { return given.empty() ? folder.parent_path() / "consent-store.json" : given; }

// MG-4365: the note of a stored consent; none = given before every withdrawal. nullopt: it doesn't read, so the consent doesn't count.
std::optional<std::int64_t> afterOf(const Json& consent) {
    const Json& a = consent["after"];
    if (a.isNull()) return 0;
    return a.isInt() && a.asInt() >= 0 ? std::optional<std::int64_t>(a.asInt()) : std::nullopt;
}

std::optional<Json> readConsent(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return std::nullopt;
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kConsentSchema) return std::nullopt;
    return j.value();
}

constexpr const char* kAccountChanged = "route.api.account_changed";
constexpr const char* kAccountChangedText = "the Claude account changed; nothing was sent; prepare the change again";

// MG-4337: the account fields of a consent. The key hides the name in the sum, and a new salt with every yes keeps two songs from
// showing that the same account pays for them.
std::string newSalt() {
    std::random_device source;
    std::string out;
    while (out.size() < 32) {
        char part[9];
        std::snprintf(part, sizeof part, "%08x", static_cast<unsigned>(source()));
        out += part;
    }
    return out;
}
std::string accountSum(const std::string& salt, const PayingAccount& a) {
    std::string all;
    for (const std::string* part : {&salt, &a.name, &a.key}) all += std::to_string(part->size()) + ":" + *part;
    const std::string sum = sha256Hex(all);
    wipeString(all);
    return sum;
}
// A stand-in without a key has no account; for a real key both fields have to be there and fit.
bool accountFits(const Json& consent, const Payer& payer) {
    if (!payer) return consent["account_salt"].isNull() && consent["account_sha256"].isNull();
    const std::string salt = consent["account_salt"].asString();
    return salt.size() == 32 && consent["account_sha256"].asString() == accountSum(salt, *payer);
}

// Nothing took this consent back. `song`: the folder name of the song.
bool stillStands(const fs::path& consentStore, const Json& consent, const std::string& song) {
    const auto after = afterOf(consent);
    const auto view = ws::ConsentWithdrawals::at(consentStore)->read();
    return after && view.ok() &&
           view.value().standing(ws::ConsentSubject::claudeApi(consent["model"].asString(), song), *after, *after) == ws::ConsentStanding::Counts;
}

// The consent files of the songs below `folder`; false: the folder is there but can't be read.
bool consentFiles(const fs::path& folder, std::vector<fs::path>& out) {
    std::error_code ec;
    const fs::path projects = folder / "projects";
    if (!fs::exists(projects, ec)) return !ec;
    auto it = fs::directory_iterator(projects, ec);
    for (; !ec && it != fs::directory_iterator(); it.increment(ec))
        if (std::error_code e; fs::is_regular_file(it->path() / "consent.json", e)) out.push_back(it->path() / "consent.json");
    return !ec;
}

// What the journal books for a failed answer (MG-1079 settle outcomes).
// MG-5240: nothing exactly when the shared rule says so or when the request never left; otherwise the worst case stays held.
SettleOutcome settleFor(const ProviderFailure& f) {
    if (keyRingCostWithoutUsage(f) != KeyRingCost::Release && !failedBeforeSending(f)) return SettleOutcome::Uncertain;
    if (f.kind == FailureKind::SpendLimit) return SettleOutcome::SpendRefused;
    return f.kind == FailureKind::RateLimited ? SettleOutcome::RateLimited : SettleOutcome::NotSent;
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
    return "Allow the Claude API for the song \"" + song + "\"?\n\nModel: " + p.model + "\nKey: " + (p.accountName.empty() ? p.keyLabel : p.accountName) + "\nCost limit: " + usd(p.capMicros, p.currency) +
           "\nWorst case of this request: " + usd(p.worstMicros, p.currency) +
           "\n\nEach request is shown before it is sent. Nothing is sent again by itself. A song with a part marked private is never sent.";
}

std::string projectKey(const std::string& projectId) { return sha256Hex(projectId).substr(0, 16); }

std::string limitLockName(const fs::path& folder) {
    std::error_code ec;
    fs::path full = fs::absolute(folder, ec).lexically_normal();
    // Short names (D:/LONGNA~1) written in full and links followed, as far as the folder exists: two studios that name one
    // song folder differently still share one cost limit lock (short-paths audit).
    std::error_code real;
    if (const fs::path onDisk = fs::weakly_canonical(full, real); !real && !onDisk.empty()) full = onDisk.lexically_normal();
    std::string name = pathToGenericUtf8(full);  // UTF-8: a name the code page cannot write is no error
    for (char& c : name)  // RECHECK c 12: one lock for two spellings of one folder, as recordLockName
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return "mg-claude-api-limit-" + sha256Hex(name).substr(0, 16);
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
            else if (j["event"].asString() == "close") open.erase(n);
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
    c.noStoredSong = j["no_stored_song"].asBool(false);  // ruling 450
    return c;
}

// MG-4803: the calls of one record whose answer arrived and was not kept. The order of the lines doesn't matter.
// Join of gate 13: two kinds of `answer` line share the event. MG-5231's (`state`, `stored`) says that an answer arrived and
// whether its file was written; MG-4803's (`way`) says how it was kept. An answer whose file was written is not lost: MG-5231
// offers it again when its song opens (ruling 487), so it isn't named as not kept.
struct AnswerLines {
    std::map<std::int64_t, Json> open, arrived;
    std::set<std::int64_t> kept, stored, unstored;  // unstored: MG-5231's line says the answer came and its file wasn't written
    void take(const Json& r) {
        const std::string event = r["event"].asString();
        const std::int64_t call = r["call"].asInt();
        if (event == "open") open[call] = r;
        else if (event == "close" && r["answer"].asString() == "arrived") arrived[call] = r;  // no `answer`: an earlier version
        else if (event == "answer" && r["way"].isString()) kept.insert(call);
        else if (event == "answer" && r["stored"].asBool(false)) stored.insert(call);
        else if (event == "answer" && r["stored"].isBool()) unstored.insert(call);
    }
    void addTo(std::vector<AnswerNotKept>& out, const std::string& project) const {
        for (const auto& [call, close] : arrived) {
            const auto o = open.find(call);
            if (o == open.end() || kept.count(call) == 1 || stored.count(call) == 1) continue;
            AnswerNotKept a{o->second["id"].asString(), project, o->second["model"].asString(), o->second["key_label"].asString(), o->second["at"].asInt()};
            if (close["cost_micros"].isInt() && close["cost_micros"].asInt() >= 0) a.costMicros = close["cost_micros"].asInt();
            a.mock = o->second["mock"].asBool(false);
            a.noStoredSong = o->second["no_stored_song"].asBool(false);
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
// can't be read (RECHECK c 3: a send is refused then too, and the notice says so); 3 (ruling 451): calls.jsonl is there but
// empty, and the cost record is damaged or can't be read: an empty file alone doesn't let the song send (MG-4776 FR-016).
bool recordEmpty(const fs::path& calls) {
    std::ifstream in(calls, std::ios::binary);
    if (!in) return false;  // can't be read: the reader of the record says so
    char ch = 0;
    while (in.get(ch))
        if (ch != ' ' && ch != '\n' && ch != '\r' && ch != '\t') return false;
    return true;
}

int recordMissing(const fs::path& project) {
    std::error_code ec;
    const bool callsThere = fs::exists(project / "calls.jsonl", ec);
    if (ec) return 0;
    const bool empty = callsThere && recordEmpty(project / "calls.jsonl");
    if (callsThere && !empty) return 0;
    const fs::path journal = project / "budget-journal.jsonl";
    const bool journalThere = fs::exists(journal, ec);
    if (ec) return empty ? 3 : 2;
    if (!journalThere) return 0;  // no journal: nothing was sent
    std::ifstream in(journal, std::ios::binary);
    if (!in) return empty ? 3 : 2;
    std::stringstream bytes;
    bytes << in.rdbuf();
    const auto details = journalRequestDetails(bytes.str());
    if (!details.ok() || details.value().damaged) return empty ? 3 : 2;
    if (empty) return 0;  // MG-4776 US4 scenario 2: the person made an empty file after checking the account
    return std::any_of(details.value().requests.begin(), details.value().requests.end(), [](const JournalRequestDetail& d) {
               return d.state == JournalRequestState::Reserved || d.state == JournalRequestState::Dispatched || d.state == JournalRequestState::Uncertain ||
                      d.state == JournalRequestState::Charged;
           })
               ? 1
               : 0;
}
}  // namespace

std::string missingRecordText(const std::string& file, bool costUnreadable, bool recordEmpty) {
    if (file.empty()) return file;
    if (recordEmpty)  // ruling 451 (owner's list): the empty file is there; the cost record must be put back too
        return "This song's record of Claude API requests is empty, and the record of its costs is damaged or can't be read, so earlier "
               "requests can't be checked. No request for this song is sent through the Claude API from the AI verbs until it can be read. "
               "The record of its costs is budget-journal.jsonl in the same folder as " + file + ". Put it back from a backup. An older copy "
               "leaves out later costs; compare it with your Claude account. Once it can be read, the studio can send again.";
    return (costUnreadable ? std::string("This song's record of Claude API requests is missing, and the record of its costs is damaged or can't be read, so "
                                         "earlier requests can't be checked.")
                           : std::string("This song's record of Claude API requests is missing, but the record of its costs shows earlier requests.")) +
           " No request for this song is sent through the Claude API from the AI verbs until you put the file back or make an empty one. The missing file is " + file + ". Put it back from a backup. If you have none, look in your Claude account for earlier "
                          "requests, then make an empty file with this name" +
           (costUnreadable ? std::string(". The record of its costs is budget-journal.jsonl in the same folder; if it can't be read, put it back from a "
                                         "backup too. An older copy leaves out later costs; compare it with your Claude account. Once it can be read, the studio can send again, and it no longer lists the earlier requests.")
                           : std::string(": the studio can send again, and it no longer lists the earlier requests."));  // RECHECK d 3
}

std::string journalNameUnder(const fs::path& folder, const fs::path& path) {
    // Reader 4: lexically only, so an opening never throws on a folder whose real path can't be resolved; a path that isn't
    // under the folder (another drive) is named in full.
    const fs::path rel = path.lexically_relative(folder);
    return rel.empty() || *rel.begin() == ".." ? path.generic_string() : rel.generic_string();
}

namespace {
std::function<void()>& afterRecordReadForTest() {
    static std::function<void()> hook;
    return hook;
}
}  // namespace

void setOpenCallsAfterRecordReadForTest(std::function<void()> hook) { afterRecordReadForTest() = std::move(hook); }

namespace {
// The open calls of one project folder (folder/projects/<key>), as openCallsOf reads them for the opened song.
OpenCallsRead openCallsInKey(const fs::path& folder, const std::string& key) {
    OpenCallsRead out;
    std::error_code ec;
    // Every step only looks: a missing folder or file is no error and nothing is made; one that is there but is not what it
    // should be (or cannot be looked at) is reported as unreadable.
    const fs::path dir = folder / "projects" / key;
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
    if (recordMissing(dir) == 3)  // ruling 451: an empty record beside a damaged cost record
        out.missingRecord = pathToUtf8(file), out.missingRecordCostUnreadable = true, out.missingRecordEmpty = true;
    const auto log = readCalls(file);
    if (!log.ok()) return out.folderUnreadable = true, out;
    for (const RecordLine& line : log.value().damaged) out.damagedLines.push_back(line.number);
    for (const RecordLine& line : log.value().newer) out.newerLines.push_back(line.number);
    std::map<std::int64_t, Json> open;
    std::map<std::string, std::int64_t> resentAt;  // original call id -> the first resend line's time
    std::set<std::string> reopened;                // ids named by `resend_of` on a new call's open line (G-code 2d)
    std::set<std::string> listed;                  // T065: every call id that has an open line
    AnswerLines answers;                           // MG-4803
    for (const auto& [line, r] : log.value().records) {
        answers.take(r);
        if (r["event"].asString() == "open") {
            open[r["call"].asInt()] = r;
            listed.insert(r["id"].asString());
            if (r["resend_of"].isString()) reopened.insert(r["resend_of"].asString());
        }
        else if (r["event"].asString() == "close") open.erase(r["call"].asInt());
        else if (r["event"].asString() == "resend") resentAt.emplace(r["resend_of"].asString(), r["at"].asInt());
    }
    if (afterRecordReadForTest()) afterRecordReadForTest()();  // T076 test seam: another window sends now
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
        const auto path = journalPathFor(folder, j);
        if (!path) c.group = OpenCallGroup::EntryDamaged;  // RECHECK f 3: where its entry is can't be told: an amount may still count
        if (path) {
            const auto& states = statesOf(*path);
            c.journalFile = journalNameUnder(folder, *path);  // reader 4: never fs::relative, which reads the disk and can throw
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
        // MG-4803: booked, so answered and paid, though the closing line is missing. Kept: nothing to tell. Not kept: named as an
        // answer not kept. Its file written (MG-5231): offered again when the song opens, so it stays a booked request here.
        if (c.group == OpenCallGroup::Booked && j["answers_recorded"].asBool(false) && answers.stored.count(n) == 0) {
            if (answers.kept.count(n) == 0) {
                AnswerNotKept a{c.id, key, c.model, c.keyLabel, c.at};
                a.mock = c.mock;
                a.noStoredSong = c.noStoredSong;
                out.answersNotKept.push_back(std::move(a));
            }
            continue;
        }
        // MG-5284 (FR-014, ruling 498): a booked call whose file is stored and that has a kept line leaves the open list as well; its
        // amount stays booked, and no closing line is written (N6).
        if (c.group == OpenCallGroup::Booked && j["answers_recorded"].asBool(false) && answers.stored.count(n) == 1 && answers.kept.count(n) == 1)
            continue;
        // g14 reading P1: the answer came and its file couldn't be written, then the studio stopped before its settlement (held,
        // or no known outcome). Its amount stays listed under MG-4716's rule, and the answer is named as not kept as well, once
        // (the person's `told` line ends that), because the record tells that it came.
        if ((c.group == OpenCallGroup::Held || c.group == OpenCallGroup::NoKnownOutcome) && j["answers_recorded"].asBool(false) &&
            answers.unstored.count(n) == 1 && answers.kept.count(n) == 0) {
            AnswerNotKept a{c.id, key, c.model, c.keyLabel, c.at};
            a.mock = c.mock;
            a.noStoredSong = c.noStoredSong;
            out.answersNotKept.push_back(std::move(a));
        }
        out.calls.push_back(std::move(c));
    }
    // T065 (RECHECK c 6): amounts the song's own journal still holds for requests this record doesn't list.
    if (const auto& own = statesOf(dir / "budget-journal.jsonl"))
        for (const auto& [id, entry] : *own)
            if (entry.second.rfind("api-call-", 0) == 0 && listed.count(entry.second) == 0 &&
                (entry.first == JournalRequestState::Reserved || entry.first == JournalRequestState::Dispatched || entry.first == JournalRequestState::Uncertain))
                ++out.unlistedHeld;
    // T076 (judge 6a): the record was read before the journal, with no lock; another window of the same song writes its
    // reservation and then, still under the limit lock, its open line. An amount seen as unlisted is checked against the
    // record read again, so that a request being sent right now isn't named as one the record doesn't list.
    if (out.unlistedHeld > 0)
        if (const auto again = readCalls(file); again.ok()) {
            for (const auto& [line, r] : again.value().records)
                if (r["event"].asString() == "open") listed.insert(r["id"].asString());
            out.unlistedHeld = 0;
            if (const auto& own = statesOf(dir / "budget-journal.jsonl"))
                for (const auto& [id, entry] : *own)
                    if (entry.second.rfind("api-call-", 0) == 0 && listed.count(entry.second) == 0 &&
                        (entry.first == JournalRequestState::Reserved || entry.first == JournalRequestState::Dispatched ||
                         entry.first == JournalRequestState::Uncertain))
                        ++out.unlistedHeld;
        }
    answers.addTo(out.answersNotKept, key);
    std::stable_sort(out.calls.begin(), out.calls.end(), [](const OpenCall& a, const OpenCall& b) { return a.at < b.at || (a.at == b.at && a.call < b.call); });
    std::stable_sort(out.answersNotKept.begin(), out.answersNotKept.end(), [](const AnswerNotKept& a, const AnswerNotKept& b) { return a.at < b.at; });
    return out;
}
}  // namespace

OpenCallsRead openCallsOf(const fs::path& folder, const std::string& projectId) {
    const std::string own = projectKey(projectId);
    OpenCallsRead out = openCallsInKey(folder, own);
    // Ruling 450: a request sent for a song that had no stored folder (the new-song window) keeps the key of a song that is gone
    // once the studio stops. Its open line carries "no_stored_song"; every opening of any song lists it, until the person settles
    // it. Only its open calls are taken from that folder; never sent again by itself.
    std::error_code ec;
    const fs::path projects = folder / "projects";
    if (out.folderUnreadable || !fs::is_directory(projects, ec)) return out;
    for (fs::directory_iterator it(projects, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string key = pathToUtf8(it->path().filename());
        if (key == own) continue;
        std::ifstream in(it->path() / "calls.jsonl", std::ios::binary);
        if (!in) continue;
        std::stringstream bytes;
        bytes << in.rdbuf();
        if (bytes.str().find("\"no_stored_song\":true") == std::string::npos) continue;  // most folders: one look, nothing more
        for (OpenCall& c : openCallsInKey(folder, key).calls)
            if (c.noStoredSong) out.calls.push_back(std::move(c));
    }
    std::stable_sort(out.calls.begin(), out.calls.end(), [](const OpenCall& a, const OpenCall& b) { return a.at < b.at || (a.at == b.at && a.call < b.call); });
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
        bool openingLineGone = false;
        for (const auto& [line, r] : log.value().records) {
            answers.take(r);
            const std::string event = r["event"].asString();
            openingLineGone = openingLineGone || ((event == "close" || event == "answer") && answers.open.count(r["call"].asInt()) == 0);
        }
        // Join of gate 13: the requests of such a song that have no closing line are named at every opening of any song (ruling
        // 450); here only its answers that were not kept, once.
        for (AnswerNotKept& a : openCallsInKey(folder, pathToUtf8(it->path().filename())).answersNotKept)
            if (a.noStoredSong) out.answersNotKept.push_back(std::move(a));
        // A song with a folder names its own damaged lines when it opens; a new song has only this place. A record with no
        // readable opening line may be either.
        const bool newSong = answers.open.empty() || std::any_of(answers.open.begin(), answers.open.end(), [](const auto& o) { return o.second["no_stored_song"].asBool(false); });
        if (newSong && (openingLineGone || !log.value().damaged.empty() || !log.value().newer.empty())) ++out.unreadableRecords;
    }
    if (ec) ++out.unreadableRecords;
    std::stable_sort(out.answersNotKept.begin(), out.answersNotKept.end(), [](const AnswerNotKept& a, const AnswerNotKept& b) { return a.at < b.at; });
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

// MG-5228: a line about a call that could not be saved. It is kept with the key of the call's opening line, so that it never goes
// to another call of the same number in a record that was begun anew.
struct KeptLine {
    std::string openKey, text;
};
struct KeptLines {
    std::timed_mutex m;
    std::map<fs::path, std::vector<KeptLine>> byRecord;
};
KeptLines& keptLines() {
    static KeptLines k;
    return k;
}
constexpr const char* kNoRecord = "route.api.record_missing";
constexpr const char* kNoSuchCall = "route.api.no_such_call";
Status appendCallLine(const fs::path& calls, const KeptLine& line, std::chrono::milliseconds wait) {
    RecordAppendOptions ao;
    ao.lockWait = wait;
    const auto added = appendRecordLine(calls, [&]() -> Result<std::string> {
        std::error_code ec;
        if (!fs::exists(calls, ec) && !ec) return bad(kNoRecord, "the record of this song's Claude API requests is not there; nothing was written");
        const auto log = readCalls(calls);
        if (!log.ok()) return log.error();
        for (const auto& [n, r] : log.value().records)
            if (r["event"].asString() == "open" && r["resend_key"].asString() == line.openKey) return line.text;
        return bad(kNoSuchCall, "the record holds no opening line of this call; nothing was written");
    }, ao);
    return added.ok() ? okStatus() : Status(added.error());
}
// The lock of `k` is held. False when a line of `calls` stays unsaved although its record is there.
bool saveKept(KeptLines& k, const fs::path& calls, std::chrono::milliseconds wait) {
    const auto it = k.byRecord.find(calls);
    if (it == k.byRecord.end()) return true;
    auto& lines = it->second;
    while (!lines.empty()) {
        const Status s = appendCallLine(calls, lines.front(), wait);
        if (!s.ok() && s.error().code == kNoRecord) return true;  // that record has its own refusal (ruling 367); the line waits for it
        if (!s.ok() && s.error().code != kNoSuchCall) return false;
        lines.erase(lines.begin());
    }
    k.byRecord.erase(it);
    return true;
}
// Saves one line about a call after the ones kept before it; false: it is not in the record.
bool addCallLine(const fs::path& calls, KeptLine line) {
    KeptLines& k = keptLines();
    const std::lock_guard<std::timed_mutex> g(k.m);
    auto& lines = k.byRecord[calls];
    lines.push_back(std::move(line));
    const std::chrono::milliseconds wait{10000};
    while (lines.size() > 1) {
        const Status s = appendCallLine(calls, lines.front(), wait);
        if (!s.ok() && s.error().code != kNoSuchCall) return false;
        lines.erase(lines.begin());
    }
    const Status s = appendCallLine(calls, lines.front(), wait);
    if (s.ok() || s.error().code == kNoSuchCall) k.byRecord.erase(calls);
    return s.ok();
}
}  // namespace

std::optional<fs::path> saveKeptRecordLines(const fs::path& folder, std::chrono::milliseconds wait) {
    KeptLines& k = keptLines();
    const std::unique_lock<std::timed_mutex> g(k.m, wait);
    if (!g.owns_lock()) return folder / "projects";  // another send is saving a line right now
    std::vector<fs::path> records;
    for (const auto& [calls, lines] : k.byRecord)
        if (calls.parent_path().parent_path().parent_path() == folder) records.push_back(calls);
    for (const fs::path& calls : records)
        if (!saveKept(k, calls, wait)) return calls.parent_path();
    return std::nullopt;
}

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
    const bool open = !read.calls.empty() || !read.damagedLines.empty() || !read.newerLines.empty() || !read.missingRecord.empty() ||
                      read.folderUnreadable || read.unlistedHeld > 0;
    if (!open && read.answersNotKept.empty() && read.givenBack.empty()) return {};
    // Wording: specs/4716-mg-4716-open-paid-calls-shown-on-reopen/contracts/reopen-notice-and-journals.md (the held group is
    // owner wording, OD-2; the other groups, "sent again by you" and "mock, never charged" are lead wording for the owner).
    // Ruling 329: one title for every open call. MG-4803 (FR-005, as 2d6d019ddf): with no request listed the title names the
    // answers, also beside a damaged or newer line or an unreadable folder; an amount held for an unlisted request and a missing
    // record speak of amounts that may have been sent, so they keep MG-4716's title.
    const bool requests = !read.calls.empty() || read.unlistedHeld > 0 || !read.missingRecord.empty();
    std::string text = !requests && !read.answersNotKept.empty() ? "Claude API answers with no record that they were kept"
                       : open                                    ? "Claude API requests whose record wasn't closed"
                                                                 : "Claude API amounts given back";  // MG-5277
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
                text += "\n\nThese requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved." + charged + counts;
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
                text += "\n\nThe spending record" + named + " can't be read. No request is sent through the Claude API from the AI verbs until it can. Close other programs that use it, or put it back from a backup. An older copy leaves out later costs; compare it with your Claude account." +
                        charged + notAgain;  // RECHECK c 9
                break;
            }
            case OpenCallGroup::NoKnownOutcome:
                text += "\n\nThese requests ended with no known outcome, and their record was not closed." + charged +
                        " Their reserved amount still counts against your cost limit. The studio did not send them again and will not send them again by itself.";
                break;
            case OpenCallGroup::Booked: text += "\n\nThese requests were answered and booked, but their record was not closed. No amount is held for them." + std::string(real ? " Their cost counts against your cost limit." : "");
                break;  // RECHECK c 11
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
            const bool unknownCost = g == OpenCallGroup::NotInRecord || g == OpenCallGroup::EntryDamaged || g == OpenCallGroup::RecordUnreadable;
            if (unknownCost && c->worstMicros >= 0) text += ", highest possible cost " + usd(c->worstMicros);  // RECHECK c 7
            if (c->resentAt >= 0) text += ", sent again by you " + utcMinute(c->resentAt);
            if (c->mock) text += ", mock, never charged";
            if (c->noStoredSong) text += ", for a new song that wasn't stored";  // ruling 450 (owner's list)
        }
        if (older > 0) text += "\nand " + std::to_string(older) + (older == 1 ? " older one" : " older ones");
    }
    if (!read.answersNotKept.empty()) text += "\n\n" + answersNotKeptText(read);
    if (!read.givenBack.empty()) {  // MG-5277 (ruling 495); wording for the owner: closeout/words-4803-4666-g13.md
        text += "\n\nThese requests were never sent: the studio stopped after it held an amount for them and before it recorded them. "
                "Nothing was charged for them, and the amount no longer counts against your cost limit.\n";
        for (const GivenBack& g : read.givenBack) {  // the journal's yyyy-MM-ddTHH:mm:ssZ as the other lines' minute
            const std::string& t = g.reservedUtc;
            text += "\n" + (t.size() == 20 ? t.substr(0, 10) + " " + t.substr(11, 5) + " UTC" : t) + " - up to " + usd(g.worstMicros);
        }
    }
    std::string tail;
    const auto add = [&tail](const std::string& t) { tail += (tail.empty() ? "" : "\n") + t; };
    if (read.unlistedHeld > 0)  // T065 (RECHECK c 6)
        add("The spending record holds " +
            (read.unlistedHeld == 1 ? std::string("an amount for 1 request") : "amounts for " + std::to_string(read.unlistedHeld) + " requests") +
            " that this song's record of Claude API requests doesn't list. " +
            (read.unlistedHeld == 1 ? "It may have been sent, and its amount still counts" : "They may have been sent, and their amounts still count") +
            " against your cost limit. The studio will not send " + (read.unlistedHeld == 1 ? "it" : "them") + " again by itself. Check your Claude account.");  // RECHECK f 2
    if (!read.damagedLines.empty()) add(damagedLinesText(read.damagedLines));  // MG-4776
    if (!read.newerLines.empty()) add(newerLinesText(read.newerLines));
    if (!read.missingRecord.empty()) add(missingRecordText(read.missingRecord, read.missingRecordCostUnreadable, read.missingRecordEmpty));
    if (read.folderUnreadable) add("The record of earlier Claude API requests can't be read.");
    if (!tail.empty()) text += "\n\n" + tail;
    return text;
}

std::size_t unknownOutcomeCount(const OpenCallsRead& read) {
    return static_cast<std::size_t>(std::count_if(read.calls.begin(), read.calls.end(), [](const OpenCall& c) {
        return c.group == OpenCallGroup::Held || c.group == OpenCallGroup::NoKnownOutcome || c.group == OpenCallGroup::NotInRecord || c.group == OpenCallGroup::EntryDamaged ||
               c.group == OpenCallGroup::RecordUnreadable;
    })) + read.unlistedHeld;  // T065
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
    o.consentStore = consentPlaceOf(o.folder, o.consentStore);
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
    return Preview{o_.model, o_.keyLabel, armLabel(), micros, o_.capMicros, {}, currencyOf(o_)};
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

bool SendKey::hold(const std::string& key) {
    std::lock_guard<std::mutex> l(m_);
    if (!key_.empty()) return false;
    key_ = key;
    return true;
}
void SendKey::clear() {
    std::lock_guard<std::mutex> l(m_);
    wipeString(key_);
}
std::optional<std::string> SendKey::key() const {
    std::lock_guard<std::mutex> l(m_);
    return key_.empty() ? std::nullopt : std::optional<std::string>(key_);
}

Result<Payer> ApiVerbRoute::payerNow() const {
    if (!o_.account) return Payer{};
    PayingAccount a = o_.account();
    if (a.key.empty()) return bad("claude.credential_missing", "no Claude API key is available; nothing was sent");
    return Payer{std::move(a)};
}

std::optional<ProviderFailure> ApiVerbRoute::payerProblem(const Payer& payer) const {
    const auto now = payerNow();
    if (!now.ok()) return makeFailure(FailureKind::CredentialMissing, now.error().code, now.error().message);
    if (now.value() == payer) return std::nullopt;
    return makeFailure(FailureKind::ConsentRequired, kAccountChanged, kAccountChangedText);
}

bool ApiVerbRoute::consentCovers(const std::string& projectId) const {
    const auto now = payerNow();
    return now.ok() && consentCovers(projectId, now.value());
}

namespace {
// MG-4440: consents that were moved away while their file could not be removed. They don't count in this program any more, for no route,
// until the person says yes anew. The song of a window has its number in that window only, so no later start meets such a file.
class EndedConsents {
public:
    void add(const fs::path& file) { change(file, true); }
    void remove(const fs::path& file) { change(file, false); }
    bool has(const fs::path& file) {
        const std::lock_guard<std::mutex> l(m_);
        return files_.count(file.lexically_normal()) != 0;
    }

private:
    void change(const fs::path& file, bool in) {
        const std::lock_guard<std::mutex> l(m_);
        if (in) files_.insert(file.lexically_normal());
        else files_.erase(file.lexically_normal());
    }
    std::mutex m_;
    std::set<fs::path> files_;
};
EndedConsents& endedConsents() {
    static EndedConsents all;
    return all;
}
}  // namespace

bool ApiVerbRoute::consentCovers(const std::string& projectId, const Payer& payer) const {
    const fs::path file = projectDir(projectId) / "consent.json";
    const auto stored = readConsent(file);
    if (!stored || endedConsents().has(file)) return false;
    const Json& c = *stored;
    return c["model"].asString() == o_.model && c["cap_micros"].asInt(-1) == o_.capMicros && c["key_label"].asString() == o_.keyLabel &&
           c["wording_sha256"].asString() == wordingOf(o_) && accountFits(c, payer) && stillStands(o_.consentStore, c, projectKey(projectId));
}

std::optional<int> countConsents(const fs::path& folder, const fs::path& consentStore, const std::string& model) {
    std::vector<fs::path> files;
    if (!consentFiles(folder, files)) return std::nullopt;
    int n = 0;
    for (const auto& f : files)
        if (const auto c = readConsent(f); c && !endedConsents().has(f) && (model.empty() || (*c)["model"].asString() == model) &&
                                           stillStands(consentPlaceOf(folder, consentStore), *c, f.parent_path().filename().string()))
            ++n;
    return n;
}

Status removeConsents(const fs::path& folder, const std::string& model) {
    std::vector<fs::path> files;
    if (!consentFiles(folder, files)) return bad("io.read", "the folder of the songs' consents can't be read");
    Status first = okStatus();
    for (const auto& f : files) {
        if (const auto c = readConsent(f); !model.empty() && (!c || (*c)["model"].asString() != model)) continue;
        std::error_code ec;
        fs::remove(f, ec);
        if (ec && first.ok()) first = bad("io.write", f.filename().string() + ": " + ec.message());
    }
    return first;
}

Status moveConsent(const fs::path& folder, const fs::path& consentStore, const std::string& from, const std::string& to) {
    if (from.empty() || to.empty() || from == to) return okStatus();
    const fs::path old = folder / "projects" / projectKey(from) / "consent.json", next = folder / "projects" / projectKey(to) / "consent.json";
    std::error_code ec, gone;
    if (!fs::exists(old, ec)) {
        if (!ec) return okStatus();
        endedConsents().add(old);
        return bad("io.read", "the consent of the new song can't be read");
    }
    const auto c = readConsent(old);
    if (c && stillStands(consentPlaceOf(folder, consentStore), *c, projectKey(from)) && !fs::exists(next, ec) && !ec) {
        fs::create_directories(next.parent_path(), ec);
        if (!ec) fs::rename(old, next, ec);  // one step: never a consent for both songs
        if (!ec) return okStatus();
    }
    fs::remove(old, gone);
    if (gone) endedConsents().add(old);
    return ec || gone ? bad("io.write", "the consent of the new song could not be moved") : okStatus();
}

Status ApiVerbRoute::grantConsent(const std::string& projectId) {
    const auto now = payerNow();
    return now.ok() ? grantConsent(projectId, now.value()) : Status(now.error());
}

Status ApiVerbRoute::grantConsent(const std::string& projectId, const Payer& payer) {
    const fs::path file = projectDir(projectId) / "consent.json";
    const auto before = readConsent(file);
    const auto record = ws::ConsentWithdrawals::at(o_.consentStore);
    const auto note = record->noteForNewConsent(before ? afterOf(*before).value_or(0) : 0);  // MG-4365: directly before storing
    if (!note.ok()) return note.error();
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    Json c = Json::object();
    c["schema"] = kConsentSchema;
    c["model"] = o_.model;
    c["cap_micros"] = Json(o_.capMicros);
    c["key_label"] = o_.keyLabel;
    c["wording_sha256"] = wordingOf(o_);
    if (payer) {  // MG-4337: how the same account is recognised; neither its name nor its key
        const std::string salt = newSalt();
        c["account_salt"] = salt;
        c["account_sha256"] = accountSum(salt, *payer);
    }
    c["at"] = Json(nowMs());
    if (note.value() > 0) c["after"] = Json(note.value());  // without a withdrawal the bytes stay as before
    auto s = writeTextAtomic(pathToUtf8(file), c.dump() + "\n", false);  // UTF-8 (MG-5231 second look a)
    if (s.ok()) endedConsents().remove(file);
    if (s.ok()) record->rememberYes(ws::ConsentSubject::claudeApi(o_.model, projectKey(projectId)));
    return s;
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
    (void)writeTextAtomic(pathToUtf8(own / kSongFile), j.dump() + "\n", false);  // without it the message names the file only
}

void forgetSongTitle(const fs::path& folder, const std::string& projectId) {
    std::error_code ec;
    fs::remove(folder / "projects" / projectKey(projectId) / kSongFile, ec);
}

// MG-5231: the stored answers of the AI verbs, in `replies` beside the call record. A name is `api-call-<n>.txt` or
// `api-call-<n>-<k>.txt` (k from 2, when the first name was taken), `<same>.used.txt` once used.
namespace {
constexpr const char* kAnswerFolder = "replies";
// MG-5284 (FR-004): the request's facts on its opening line; codes and numbers only. Empty facts write nothing.
void writeRequestFacts(Json& open, const RequestFacts& f) {
    if (f.verb.empty()) return;
    const auto strings = [](const std::vector<std::string>& v) {
        Json a = Json::array();
        for (const auto& s : v) a.push(Json(s));
        return a;
    };
    open["verb"] = f.verb;
    if (!f.branch.empty()) open["branch"] = f.branch;
    if (!f.baseRevision.empty()) open["base_revision"] = f.baseRevision;
    if (f.occurrence) open["occurrence"] = Json(*f.occurrence);
    if (!f.lanes.empty()) open["lanes"] = strings(f.lanes);
    if (f.ticks) {
        Json t = Json::array();
        t.push(Json(f.ticks->first));
        t.push(Json(f.ticks->second));
        open["ticks"] = t;
    }
    if (!f.fields.empty()) open["fields"] = strings(f.fields);
    if (!f.dialect.empty()) open["dialect"] = f.dialect;
}
// MG-5284: the facts read back from an opening line; nullopt for a line without them (an older version: "facts unknown").
std::optional<RequestFacts> readRequestFacts(const Json& open) {
    if (!open["verb"].isString() || open["verb"].asString().empty()) return std::nullopt;
    const auto strings = [](const Json& a) {
        std::vector<std::string> v;
        if (a.isArray())
            for (const auto& s : a.asArray()) v.push_back(s.asString());
        return v;
    };
    RequestFacts f;
    f.verb = open["verb"].asString();
    f.branch = open["branch"].asString();
    f.baseRevision = open["base_revision"].asString();
    if (open["occurrence"].isInt()) f.occurrence = open["occurrence"].asInt();
    f.lanes = strings(open["lanes"]);
    if (const Json& t = open["ticks"]; t.isArray() && t.size() == 2 && t.asArray()[0].isInt() && t.asArray()[1].isInt())
        f.ticks = std::make_pair(t.asArray()[0].asInt(), t.asArray()[1].asInt());
    f.fields = strings(open["fields"]);
    f.dialect = open["dialect"].asString();
    return f;
}
// MG-5284 (FR-004, third reading, low point): whether the facts hold everything their verb needs before Apply; a Question and the
// brief part need none (they are never applied); an unknown verb never has its facts.
bool factsComplete(const RequestFacts& f) {
    if (f.verb == "ask" || f.verb == "brief") return true;
    if (f.branch.empty()) return false;
    if (f.verb == "create") return !f.dialect.empty();
    if (f.verb == "section_edit") return !f.baseRevision.empty() && f.occurrence && !f.lanes.empty() && f.ticks;
    if (f.verb == "global_change") return !f.baseRevision.empty() && !f.fields.empty();
    return false;
}
struct AnswerName {
    std::int64_t call = 0, k = 1;
    bool used = false;
    bool taken = false;       // MG-5284: `.<ms>.taken.txt`, or a taken name without a readable time (V3)
    std::int64_t takenAt = -1;  // MG-5284: the take time from the name; -1 when it can't be read
};
std::optional<AnswerName> answerName(const std::string& name) {
    const std::string head = "api-call-", tail = ".txt";
    if (name.rfind(head, 0) != 0 || name.size() <= head.size() + tail.size() || name.compare(name.size() - tail.size(), tail.size(), tail) != 0)
        return std::nullopt;
    AnswerName a;
    std::string mid = name.substr(head.size(), name.size() - head.size() - tail.size());
    if (mid.size() > 5 && mid.compare(mid.size() - 5, 5, ".used") == 0) {
        a.used = true;
        mid.resize(mid.size() - 5);
    } else if (mid.size() > 6 && mid.compare(mid.size() - 6, 6, ".taken") == 0) {
        // MG-5284 (N9, V3): `<answer>.<ms>.taken.txt`; anything else between the name and `.taken.txt` is a taken name whose time
        // can't be read: still known, so Delete removes it and the money checks see it.
        a.taken = true;
        mid.resize(mid.size() - 6);
        if (const auto dot = mid.find('.'); dot != std::string::npos) {
            const std::string ms = mid.substr(dot + 1);
            if (!ms.empty() && ms.size() < 16 && ms.find_first_not_of("0123456789") == std::string::npos) a.takenAt = std::stoll(ms);
            mid.resize(dot);
        }
    }
    const auto dash = mid.find('-');
    const std::string n = mid.substr(0, dash), k = dash == std::string::npos ? std::string() : mid.substr(dash + 1);
    const auto digits = [](const std::string& t) { return !t.empty() && t.size() < 16 && t.find_first_not_of("0123456789") == std::string::npos; };
    if (!digits(n) || (dash != std::string::npos && !digits(k))) return std::nullopt;
    a.call = std::stoll(n);
    if (!k.empty()) a.k = std::stoll(k);
    if (a.call < 1 || (dash != std::string::npos && a.k < 2)) return std::nullopt;
    return a;
}
// MG-5231 FR-015: whether `replies` holds a file of this call (used or not); Unknown when the folder can't be looked at.
enum class AnswerOnDisk { None, Found, Unknown };
AnswerOnDisk answerOnDisk(const fs::path& dir, const std::string& callId) {
    std::error_code ec;
    const bool there = fs::exists(dir, ec);
    if (ec) return AnswerOnDisk::Unknown;
    if (!there) return AnswerOnDisk::None;
    if (!fs::is_directory(dir, ec)) return AnswerOnDisk::Unknown;
    fs::directory_iterator it(dir, ec), end;
    for (; !ec && it != end; it.increment(ec))
        if (const auto a = answerName(pathToUtf8(it->path().filename())); a && "api-call-" + std::to_string(a->call) == callId)
            return AnswerOnDisk::Found;
    return ec ? AnswerOnDisk::Unknown : AnswerOnDisk::None;
}
// MG-5231 FR-005: the folder can be made and written; checked before a send.
bool answerFolderUsable(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (!fs::is_directory(dir, ec)) return false;
    const fs::path probe = dir / ".write-check";
    if (!writeTextAtomic(pathToUtf8(probe), "", false).ok()) return false;  // UTF-8, as every path here (second look a)
    fs::remove(probe, ec);
    return true;
}
// MG-5284 (V2): an answer's own name, `api-call-<n>[-k]`.
std::string stemOf(const AnswerName& a) { return "api-call-" + std::to_string(a.call) + (a.k > 1 ? "-" + std::to_string(a.k) : std::string()); }
// MG-5284: the taken file of one answer and its name, of exactly that take time when one is given (M1); nullopt when there is none
// or the folder can't be read.
std::optional<std::pair<fs::path, AnswerName>> takenFileOf(const fs::path& dir, const std::string& answer, std::optional<std::int64_t> at = std::nullopt) {
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (const auto a = answerName(pathToUtf8(it->path().filename()));
            a && a->taken && stemOf(*a) == answer && (!at || a->takenAt == *at) && it->is_regular_file(ec))
            return std::make_pair(it->path(), *a);
    return std::nullopt;
}
// MG-5284 (FR-015): whether a taken file of `stem` lies in `dir`; true when the folder can't be looked at (a store never takes a name
// it can't be sure of).
bool takenThere(const fs::path& dir, const std::string& stem) {
    std::error_code ec;
    if (!fs::exists(dir, ec)) return bool(ec);
    fs::directory_iterator it(dir, ec), end;
    for (; !ec && it != end; it.increment(ec))
        if (const auto a = answerName(pathToUtf8(it->path().filename())); a && a->taken && stemOf(*a) == stem) return true;
    return bool(ec);
}
// MG-5284: the unused (and, MG-5284, taken) answers in one key's answers folder. V2: a file gets a request's state and facts only
// when its text's sha256 equals the sha256 on that request's answer line; otherwise both are unknown.
std::vector<std::pair<AnswerName, UnusedAnswer>> answersIn(const fs::path& folder, const std::string& key) {
    std::vector<std::pair<AnswerName, UnusedAnswer>> found;
    std::error_code ec;
    const fs::path dir = folder / "projects" / key / kAnswerFolder;
    struct Line {
        std::string sha256, state;
        Json open;  // the request's opening line before it; null when there was none
    };
    std::map<std::string, std::vector<Line>> lines;  // call id -> its answer lines, in the record's order
    if (const auto log = readCalls(folder / "projects" / key / "calls.jsonl"); log.ok()) {
        std::map<std::string, Json> opens;
        for (const auto& rec : log.value().records) {
            const std::string event = rec.json["event"].asString(), id = rec.json["id"].asString();
            if (event == "open") opens[id] = rec.json;
            if (event == "answer" && rec.json["state"].isString())
                lines[id].push_back({rec.json["sha256"].asString(), rec.json["state"].asString(), opens.count(id) ? opens[id] : Json()});
        }
    }
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        const auto a = answerName(name);
        if (!a || a->used || !it->is_regular_file(ec)) continue;
        UnusedAnswer u;
        u.file = pathToGenericUtf8(it->path());
        u.callId = "api-call-" + std::to_string(a->call);
        u.answer = stemOf(*a);
        u.key = key;
        u.taken = a->taken;
        u.takenAt = a->takenAt;
        std::ifstream in(it->path(), std::ios::binary);
        if (!in) {
            u.problem = "it can't be opened";
        } else {
            std::stringstream bytes;
            bytes << in.rdbuf();
            if (in.bad()) u.problem = "it can't be read";
            else u.text = bytes.str();
        }
        if (u.problem.empty())
            if (const auto l = lines.find(u.callId); l != lines.end()) {
                const std::string sha = sha256Hex(u.text);
                for (auto line = l->second.rbegin(); line != l->second.rend(); ++line)
                    if (line->sha256 == sha) {
                        u.state = line->state;
                        if (auto f = readRequestFacts(line->open)) u.factsKnown = factsComplete(*f), u.facts = std::move(*f);
                        if (line->open.isObject()) {  // N7: the opening line's model and request sha256 name a candidate kept from it
                            u.model = line->open["model"].asString();
                            u.requestSha256 = line->open["request_sha256"].asString();
                            u.askedAtMs = line->open["at"].asInt();
                        }
                        break;
                    }
            }
        u.applicable = u.state == "whole";  // FR-016: without its answer line it can't be told
        found.emplace_back(*a, std::move(u));
    }
    return found;
}
std::vector<UnusedAnswer> newestFirst(std::vector<std::pair<AnswerName, UnusedAnswer>> found) {
    std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) {
        return x.first.call != y.first.call ? x.first.call > y.first.call : x.first.k > y.first.k;
    });
    std::vector<UnusedAnswer> out;
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}
// MG-5284 (FR-009): `projects/<key>/song-stored`. "being stored in <id>" (Storing) or "stored in <id>" (Stored); None when there is
// none; Unreadable when it is there but can't be read or says neither (core reading section 2): never taken for "no mark".
struct SongStoredMark {
    enum class State { None, Storing, Stored, Unreadable } state = State::None;
    std::string songId;
};
const char* const kSongStored = "song-stored";
SongStoredMark songStoredMark(const fs::path& folder, const std::string& key) {
    SongStoredMark m;
    const fs::path file = folder / "projects" / key / kSongStored;
    std::error_code ec;
    if (!fs::exists(file, ec) && !ec) return m;
    m.state = SongStoredMark::State::Unreadable;  // until it reads as one of the two
    std::ifstream in(file, std::ios::binary);
    std::string line;
    if (ec || !fs::is_regular_file(file, ec) || !in || !std::getline(in, line)) return m;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    for (const auto& [head, state] : {std::pair<std::string, SongStoredMark::State>{"being stored in ", SongStoredMark::State::Storing},
                                      std::pair<std::string, SongStoredMark::State>{"stored in ", SongStoredMark::State::Stored}})
        if (line.rfind(head, 0) == 0 && line.size() > head.size()) {
            m.state = state;
            m.songId = line.substr(head.size());
            return m;
        }
    return m;
}
// Whether a key's record says that its requests were made without a stored song (ruling 450's `no_stored_song`); false when the
// record can't be read.
bool newSongKey(const fs::path& folder, const std::string& key) {
    const auto log = readCalls(folder / "projects" / key / "calls.jsonl");
    if (!log.ok()) return false;
    for (const auto& rec : log.value().records)
        if (rec.json["event"].asString() == "open" && rec.json["no_stored_song"].asBool(false)) return true;
    return false;
}
bool songIdOnly(const std::string& key, const std::string& songId) {
    const bool keyOk = key.size() == 16 && key.find_first_not_of("0123456789abcdef") == std::string::npos;
    return keyOk && !songId.empty() && songId.size() <= 200 && songId.find_first_of("/\\\r\n:\"") == std::string::npos;
}
Status writeSongStoredMark(const fs::path& folder, const std::string& key, const std::string& songId, const std::string& head,
                           const std::string& ownTaken) {
    if (!songIdOnly(key, songId))
        return bad("route.api.mark_refused", "the song-stored mark takes a song id only, never a path");
    // Core reading section 2, gap 3: a mark that names another song, or that can't be read, is never replaced while the key still has
    // a taken answer (a window may be storing it into that song). A key whose answers folder can't be looked at counts as having one.
    if (const SongStoredMark now = songStoredMark(folder, key);
        now.state == SongStoredMark::State::Unreadable || (now.state != SongStoredMark::State::None && now.songId != songId)) {
        bool taken = false;
        std::error_code de;
        const fs::path dir = folder / "projects" / key / kAnswerFolder;
        if (fs::exists(dir, de) || de) {
            fs::directory_iterator it(dir, de), end;
            for (; !de && it != end && !taken; it.increment(de)) {
                const std::string name = pathToUtf8(it->path().filename());
                const bool own = !ownTaken.empty() && name.rfind(ownTaken + ".", 0) == 0;  // finding 5: the caller's own take
                if (const auto a = answerName(name); a && a->taken && !own) taken = true;
            }
            taken = taken || bool(de);
        }
        if (taken)
            return bad("route.api.mark_refused", "the song-stored mark names another song, or can't be read, while one of its answers is taken; it is left as it is");
    }
    std::error_code ec;
    fs::create_directories(folder / "projects" / key, ec);
    return platform::saveAtomic(folder / "projects" / key / kSongStored, head + songId + "\n");
}
}  // namespace

// MG-5354: `projects/<key>/stored-songs.jsonl`: every song that was stored from this record, one line for each. The mark above names only
// the last one, because it decides who is offered the unused answers.
namespace {
const char* const kStoredSongs = "stored-songs.jsonl";
const char* const kStoredSongSchema = "mg.studio_api_song/1";

std::optional<std::set<std::string>> storedSongsOf(const fs::path& folder, const std::string& key) {  // nullopt: a part can't be read
    const auto lines = readRecordLines(folder / "projects" / key / kStoredSongs);
    if (!lines.ok()) return std::nullopt;
    std::set<std::string> songs;
    for (const RecordLine& line : lines.value()) {
        const auto j = Json::parse(line.text);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kStoredSongSchema || !j.value()["song"].isString()) return std::nullopt;
        songs.insert(j.value()["song"].asString());
    }
    return songs;
}

struct CostState {
    std::string request;
    JournalRequestState state = JournalRequestState::Reserved;
};
std::map<std::string, CostState> costStatesIn(const fs::path& journal) {  // by reservation; empty when it is missing or can't be read
    std::map<std::string, CostState> out;
    std::ifstream in(journal, std::ios::binary);
    if (!in) return out;
    std::stringstream bytes;
    bytes << in.rdbuf();
    if (const auto details = journalRequestDetails(bytes.str()); details.ok())
        for (const JournalRequestDetail& d : details.value().requests) out[d.id] = {d.request, d.state};
    return out;
}

// The requests in one record. The costs are read first: a request that starts meanwhile is then never taken for a missing one.
void addSendsOf(const fs::path& folder, const std::string& key, SongSends& out) {
    const fs::path dir = folder / "projects" / key;
    const auto costs = costStatesIn(dir / "budget-journal.jsonl");
    if (recordMissing(dir) != 0) out.unreadable = true;  // ruling 367
    const auto log = readCalls(dir / "calls.jsonl");
    if (!log.ok()) {
        out.unreadable = true;
        return;
    }
    out.damagedLines += log.value().damaged.size() + log.value().newer.size();
    std::set<std::int64_t> opened, closed;
    std::set<std::string> listed;  // call id and reservation; the call id alone where a line names no reservation
    for (const auto& rec : log.value().records) {
        const std::string event = rec.json["event"].asString();
        if (event == "open") {
            opened.insert(rec.json["call"].asInt());
            listed.insert(rec.json["id"].asString() + "|" + rec.json["reservation"].asString());
        } else if (event == "close" || event == "answer") {
            if (event == "close") closed.insert(rec.json["call"].asInt());
            if (opened.count(rec.json["call"].asInt()) == 0) out.unreadable = true;  // its opening line is gone
        }
    }
    // A request that was given to the network and that this record doesn't list: a part of the record is gone, also when the person made
    // an empty file so that this song can send again (MG-4776).
    for (const auto& [reservation, cost] : costs) {
        const bool never = cost.state == JournalRequestState::Reserved || cost.state == JournalRequestState::Released || cost.state == JournalRequestState::NotSent;
        if (!never && cost.request.rfind("api-call-", 0) == 0 && listed.count(cost.request + "|" + reservation) == 0 && listed.count(cost.request + "|") == 0)
            out.unreadable = true;
    }
    std::map<fs::path, std::map<std::string, CostState>> shared;  // calls from before MG-4716 have their costs elsewhere
    for (const auto& rec : log.value().records) {
        const Json& j = rec.json;
        if (j["event"].asString() != "open" || j["mock"].asBool(false)) continue;
        if (const auto path = journalPathFor(folder, j)) {
            if (shared.count(*path) == 0) shared[*path] = costStatesIn(*path);
            const auto& states = shared[*path];
            const auto cost = states.find(j["reservation"].asString());
            if (cost != states.end() && cost->second.request == j["id"].asString() && cost->second.state == JournalRequestState::NotSent) continue;
        }
        out.sends.push_back({j["at"].asInt(), j["model"].asString(), closed.count(j["call"].asInt()) != 0});
    }
}
}  // namespace

Status linkStoredSong(const fs::path& folder, const std::string& key, const std::string& songId) {
    if (!songIdOnly(key, songId)) return bad("route.api.mark_refused", "the list of stored songs takes a song id only, never a path");
    std::error_code ec;
    const fs::path dir = folder / "projects" / key;
    if (!fs::exists(dir, ec) && !ec) return okStatus();  // nothing was asked under this key
    const auto known = storedSongsOf(folder, key);
    std::vector<std::string> add{songId};
    // The song that the mark names now: an earlier version wrote only the mark, and the next one replaces it.
    if (const SongStoredMark mark = songStoredMark(folder, key); mark.state != SongStoredMark::State::Unreadable && !mark.songId.empty() && mark.songId != songId)
        add.insert(add.begin(), mark.songId);
    for (const std::string& song : add) {
        if (known && known->count(song) != 0) continue;
        if (auto s = appendRecordLine(dir / kStoredSongs, Json(JsonObject{{"schema", kStoredSongSchema}, {"song", song}}).dump()); !s.ok()) return s.error();
    }
    return okStatus();
}

SongSends songSends(const fs::path& folder, const std::string& projectId) {
    SongSends out;
    const std::string own = projectKey(projectId);
    const fs::path projects = folder / "projects";
    std::vector<std::string> keys{own};
    std::error_code ec;
    for (const fs::path& step : {folder, projects, projects / own}) {
        const bool there = fs::exists(step, ec);
        if (ec || (there && !fs::is_directory(step, ec))) return out.unreadable = true, out;
        if (!there) break;
    }
    if (fs::is_directory(projects, ec)) {
        fs::directory_iterator it(projects, ec), end;
        for (; !ec && it != end; it.increment(ec)) {
            const std::string key = pathToUtf8(it->path().filename());
            if (key == own) continue;
            const SongStoredMark mark = songStoredMark(folder, key);
            const auto songs = storedSongsOf(folder, key);
            if (mark.state == SongStoredMark::State::Unreadable || !songs) out.unreadable = true;  // it may name this song
            if ((mark.state != SongStoredMark::State::None && mark.songId == projectId) || (songs && songs->count(projectId) != 0)) keys.push_back(key);
        }
        if (ec) out.unreadable = true;
    }
    for (const std::string& key : keys) addSendsOf(folder, key, out);
    return out;
}

std::optional<Error> ApiVerbRoute::keptRecordProblem() const {
    auto held = saveKeptRecordLines(o_.folder);
    if (!held) return std::nullopt;
    // Owner wording (MG-5228, draft): as for Claude Code (MG-4707).
    return bad("route.api.record_unwritable", "Not sent: the record of the last Claude API call could not be saved in " + pathToUtf8(held->make_preferred()) +
                                                  ". Every new try saves it first, so the Claude API goes on as soon as that folder can be written to "
                                                  "again; no restart is needed.");
}

std::optional<Error> ApiVerbRoute::answerPlaceProblem(const std::string& projectId) const {
    const fs::path answers = projectDir(projectId) / kAnswerFolder;
    if (answerFolderUsable(answers)) return std::nullopt;
    return Error{"route.api.answer_folder_unwritable", "the folder for this song's answers (" + pathToUtf8(answers) +
                                                           ") can't be made or written, so an answer couldn't be kept; nothing was sent"};
}

std::vector<UnusedAnswer> unusedAnswers(const fs::path& folder, const std::string& projectId) {
    auto found = answersIn(folder, projectKey(projectId));
    std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) {
        // FR-016: whole ones first, then those that can't be told (no answer line), then refused or cut-off texts
        const auto rank = [](const UnusedAnswer& u) { return u.applicable ? 0 : u.state.empty() ? 1 : 2; };
        if (rank(x.second) != rank(y.second)) return rank(x.second) < rank(y.second);
        return x.first.call != y.first.call ? x.first.call > y.first.call : x.first.k > y.first.k;
    });
    std::vector<UnusedAnswer> out;
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}


// MG-5284 T013 (FR-009, N4): the answers of new songs that were never stored, and of a stored song through its mark.
std::vector<UnusedAnswer> newSongAnswers(const fs::path& folder) {
    std::vector<std::pair<AnswerName, UnusedAnswer>> found;
    const std::string shared = projectKey(kSharedSongKey);  // songs without a workspace: counted only (MG-5231 FR-014)
    std::error_code ec;
    for (fs::directory_iterator it(folder / "projects", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string key = pathToUtf8(it->path().filename());
        if (key == shared || !it->is_directory(ec)) continue;
        const SongStoredMark mark = songStoredMark(folder, key);
        if (mark.state == SongStoredMark::State::Stored || !newSongKey(folder, key)) continue;
        for (auto& f : answersIn(folder, key)) {
            f.second.newSong = true;
            if (mark.state == SongStoredMark::State::Unreadable) {  // a song may hold it: shown, never applied, with the reason
                f.second.markUnreadable = true;
                f.second.applicable = false;
            }
            if (mark.state == SongStoredMark::State::Storing) f.second.storingIn = mark.songId;
            found.push_back(std::move(f));
        }
    }
    return newestFirst(std::move(found));
}
UnreadAnswers newSongAnswersUnread(const fs::path& folder) {
    UnreadAnswers out;
    out.folder = pathToUtf8(fs::path(folder / "projects").make_preferred());
    const std::string shared = projectKey(kSharedSongKey);
    std::error_code ec;
    for (fs::directory_iterator it(folder / "projects", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string key = pathToUtf8(it->path().filename());
        if (key == shared || !it->is_directory(ec)) continue;
        if (songStoredMark(folder, key).state == SongStoredMark::State::Stored) continue;
        const auto log = readCalls(folder / "projects" / key / "calls.jsonl");
        std::error_code fe;
        const bool missing = !fs::exists(folder / "projects" / key / "calls.jsonl", fe) || fe;
        const bool unread = missing || !log.ok() || !log.value().damaged.empty() || !log.value().newer.empty();
        if (!unread || newSongKey(folder, key)) continue;  // a readable new song's record: its answers are in newSongAnswers
        std::error_code de;
        for (fs::directory_iterator a(folder / "projects" / key / kAnswerFolder, de), aend; !de && a != aend; a.increment(de))
            if (const auto n = answerName(pathToUtf8(a->path().filename())); n && !n->used) ++out.count;
    }
    return out;
}
std::vector<UnusedAnswer> storedSongAnswers(const fs::path& folder, const std::string& songId) {
    std::vector<std::pair<AnswerName, UnusedAnswer>> found;
    if (songId.empty()) return {};
    std::error_code ec;
    for (fs::directory_iterator it(folder / "projects", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string key = pathToUtf8(it->path().filename());
        if (!it->is_directory(ec)) continue;
        if (const SongStoredMark mark = songStoredMark(folder, key); mark.state != SongStoredMark::State::Stored || mark.songId != songId) continue;
        for (auto& f : answersIn(folder, key)) found.push_back(std::move(f));
    }
    return newestFirst(std::move(found));
}
namespace {
std::atomic<void (*)()>& afterTakeHook() {
    static std::atomic<void (*)()> hook{nullptr};
    return hook;
}
std::atomic<void (*)()>& beforeMarkHook() {
    static std::atomic<void (*)()> hook{nullptr};
    return hook;
}
void beforeMarkForTest() {
    if (const auto hook = beforeMarkHook().load()) hook();
}
}  // namespace
void setAfterTakeForTest(void (*hook)()) { afterTakeHook() = hook; }
void setBeforeMarkForTest(void (*hook)()) { beforeMarkHook() = hook; }

Status markSongStoring(const fs::path& folder, const std::string& key, const std::string& songId, const std::string& ownTaken) {
    return writeSongStoredMark(folder, key, songId, "being stored in ", ownTaken);
}
Status markSongStored(const fs::path& folder, const std::string& key, const std::string& songId, const std::string& ownTaken) {
    beforeMarkForTest();
    return writeSongStoredMark(folder, key, songId, "stored in ", ownTaken);
}

bool markAnswerUsed(const std::string& file) {
    beforeMarkForTest();
    if (file.empty()) return false;
    const fs::path p = pathFromUtf8(file);
    const auto a = answerName(pathToUtf8(p.filename()));
    if (!a || a->used || a->taken || pathToUtf8(p.parent_path().filename()) != kAnswerFolder) return false;  // a taken one: settleTaken
    const std::string name = pathToUtf8(p.filename());
    const fs::path used = p.parent_path() / pathFromUtf8(name.substr(0, name.size() - 4) + ".used.txt");
    std::error_code ec;
    if (!fs::is_regular_file(p, ec) || fs::exists(used, ec)) return false;
    fs::rename(p, used, ec);
    return !ec;
}

bool unmarkAnswerUsed(const std::string& usedFile) {
    if (usedFile.empty()) return false;
    const fs::path p = pathFromUtf8(usedFile);
    const std::string name = pathToUtf8(p.filename());
    const auto a = answerName(name);
    if (!a || !a->used || pathToUtf8(p.parent_path().filename()) != kAnswerFolder) return false;
    const fs::path back = p.parent_path() / pathFromUtf8(name.substr(0, name.size() - 9) + ".txt");
    std::error_code ec;
    if (!fs::is_regular_file(p, ec) || fs::exists(back, ec)) return false;
    fs::rename(p, back, ec);
    return !ec;
}

std::string usedAnswerFile(const std::string& file) {
    const std::string tail = ".txt";
    if (file.size() < tail.size() || file.compare(file.size() - tail.size(), tail.size(), tail) != 0) return file;
    return file.substr(0, file.size() - tail.size()) + ".used.txt";
}

void forgetAnswers(const fs::path& folder, const std::string& projectId) {
    // FR-013: only this route's answer files (used and unused); the folder goes only when nothing else is in it.
    std::error_code ec;
    const fs::path dir = folder / "projects" / projectKey(projectId) / kAnswerFolder;
    std::vector<fs::path> mine;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (const std::string name = pathToUtf8(it->path().filename()); answerName(name) || name == ".write-check") mine.push_back(it->path());
    for (const auto& f : mine) fs::remove(f, ec);
    if (fs::is_empty(dir, ec) && !ec) fs::remove(dir, ec);
}

// MG-5277 (ruling 495): which studios are running. A studio marks itself in <folder>/running before its first reservation
// there: a file `<start ms>-<token>.run` and a named lock of the same token, both kept until the process ends. A file whose
// lock is free belongs to a studio that has ended.
namespace {
constexpr const char* kRunningFolder = "running";
std::string runningLockName(const fs::path& folder, const std::string& token) {
    return "mg-claude-api-run-" + sha256Hex(limitLockName(folder) + "|" + token).substr(0, 16);
}
struct RunningMark {
    std::string token;
    std::int64_t startMs = 0;
};
// MG-5306: the thread that holds the marks' locks. On Windows a named lock belongs to the thread that took it and goes when that
// thread ends, and a send runs on a pool thread that ends after 30 s without work. So the locks are taken by one thread of this
// process that is started with the first mark and never ends; the process's end lets them go. Its state is made once and never
// destroyed, so nothing waits on a destroyed object when the program ends. The same on every platform.
class MarkHolder {
public:
    // Takes the lock `name` on the holding thread and keeps it; false when it can't be taken now or the thread can't start.
    static bool take(const std::string& name) {
        MarkHolder* h = instance();
        if (!h) return false;
        std::promise<bool> answer;
        std::future<bool> got = answer.get_future();
        {
            std::lock_guard<std::mutex> g(h->mutex_);
            h->asks_.emplace_back(name, std::move(answer));
        }
        h->wake_.notify_one();
        return got.get();
    }

private:
    // MG-5306 (F1): only a holding thread that started is kept; when it couldn't start, the next call tries again.
    static MarkHolder* instance() {
        static std::mutex* const starting = new std::mutex;  // never destroyed, like the holder
        static MarkHolder* holder = nullptr;
        std::lock_guard<std::mutex> g(*starting);
        if (holder) return holder;
        auto* h = new MarkHolder;  // never deleted once started, on purpose
        try {
            if (failNextStart().exchange(false))
                throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again));
            std::thread([h] { h->run(); }).detach();
        } catch (const std::system_error&) {
            delete h;
            return nullptr;
        }
        holder = h;
        return holder;
    }

public:
    static std::atomic<bool>& failNextStart() {
        static std::atomic<bool> fail{false};
        return fail;
    }

private:
    void run() {
        std::vector<std::unique_ptr<platform::NamedProcessLock>> held;  // only this thread touches it
        for (;;) {
            std::unique_lock<std::mutex> g(mutex_);
            wake_.wait(g, [this] { return !asks_.empty(); });
            auto ask = std::move(asks_.front());
            asks_.pop_front();
            g.unlock();
            auto lock = std::make_unique<platform::NamedProcessLock>(ask.first);
            const bool ok = lock->acquire(false);
            if (ok) held.push_back(std::move(lock));
            ask.second.set_value(ok);
        }
    }
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<std::pair<std::string, std::promise<bool>>> asks_;
};
// MG-5306: the start and the token of a run file's name `<start ms>-<token>.run` (start 1 to 18 digits, token not empty);
// nullopt for any other name, which is passed over.
std::optional<std::pair<std::int64_t, std::string>> runFileName(const std::string& name) {
    const std::size_t dash = name.find('-');
    if (dash == std::string::npos || name.size() < 4 || name.compare(name.size() - 4, 4, ".run") != 0) return std::nullopt;
    if (dash + 1 >= name.size() - 4) return std::nullopt;  // no token
    const std::string start = name.substr(0, dash), token = name.substr(dash + 1, name.size() - 4 - dash - 1);
    if (start.empty() || start.size() > 18 || start.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    return std::make_pair(std::stoll(start), token);
}
std::mutex& runningMutex() {
    static std::mutex m;
    return m;
}
std::map<std::string, RunningMark>& runningHere() {  // by limitLockName(folder)
    static std::map<std::string, RunningMark> marks;
    return marks;
}
// The earliest start among the studios still running in `folder`, this process included when it is marked there;
// int64 max when none is; nullopt when that can't be told. `ended` gets the files of studios that have ended; the caller removes
// them only when it writes anyway (an opening that gives nothing back writes nothing, MG-4716 SC-001).
std::optional<std::int64_t> earliestRunningStart(const fs::path& folder, std::vector<fs::path>& ended) {
    std::int64_t earliest = std::numeric_limits<std::int64_t>::max();
    std::string own;
    {
        std::lock_guard<std::mutex> g(runningMutex());
        if (const auto it = runningHere().find(limitLockName(folder)); it != runningHere().end()) own = it->second.token, earliest = it->second.startMs;
    }
    const fs::path dir = folder / kRunningFolder;
    std::error_code ec;
    const bool there = fs::exists(dir, ec);
    if (ec) return std::nullopt;
    if (!there) return earliest;
    fs::directory_iterator it(dir, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const auto run = runFileName(pathToUtf8(it->path().filename()));
        if (!run) continue;  // MG-5306: a stray name is passed over, never removed; a studio writes only run files here
        const auto& [startMs, token] = *run;
        if (token == own) continue;
        platform::NamedProcessLock probe(runningLockName(folder, token));
        if (probe.acquire(false)) {  // its studio has ended: the lock went with its process
            ended.push_back(it->path());
            continue;
        }
        if (probe.createFailed()) return std::nullopt;
        earliest = std::min<std::int64_t>(earliest, startMs);
    }
    if (ec) return std::nullopt;
    return earliest;
}
// Seconds since 1970 of `yyyy-MM-ddTHH:mm:ssZ` (the budget journal's time); nullopt for anything else.
std::optional<std::int64_t> utcSeconds(const std::string& t) {
    if (t.size() != 20 || t[4] != '-' || t[7] != '-' || t[10] != 'T' || t[13] != ':' || t[16] != ':' || t[19] != 'Z') return std::nullopt;
    const auto num = [&](std::size_t at, std::size_t n) -> std::optional<std::int64_t> {
        std::int64_t v = 0;
        for (std::size_t i = at; i < at + n; ++i) {
            if (t[i] < '0' || t[i] > '9') return std::nullopt;
            v = v * 10 + (t[i] - '0');
        }
        return v;
    };
    const auto y = num(0, 4), m = num(5, 2), d = num(8, 2), hh = num(11, 2), mm = num(14, 2), ss = num(17, 2);
    if (!y || !m || !d || !hh || !mm || !ss || *m < 1 || *m > 12 || *d < 1 || *d > 31 || *hh > 23 || *mm > 59 || *ss > 60) return std::nullopt;
    const std::int64_t yy = *y - (*m <= 2 ? 1 : 0), era = (yy >= 0 ? yy : yy - 399) / 400, yoe = yy - era * 400;  // days from civil
    const std::int64_t doy = (153 * (*m + (*m > 2 ? -3 : 9)) + 2) / 5 + *d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + doe - 719468) * 86400 + *hh * 3600 + *mm * 60 + *ss;
}
}  // namespace

void failNextMarkThreadStartForTest() { MarkHolder::failNextStart() = true; }

bool markStudioRunning(const fs::path& folder) {
    const std::string name = limitLockName(folder);
    std::lock_guard<std::mutex> g(runningMutex());
    if (runningHere().count(name)) return true;
    RunningMark mark;
    std::random_device rd;
    std::string seed = std::to_string(nowMs());
    for (int i = 0; i < 8; ++i) seed += "|" + std::to_string(rd());
    mark.token = sha256Hex(seed).substr(0, 24);
    mark.startMs = nowMs();
    // MG-5306: held by the holding thread, so the mark lasts as long as the process, whatever thread made this send.
    if (!MarkHolder::take(runningLockName(folder, mark.token))) return false;  // left unmarked; tried again at the next send
    std::error_code ec;
    fs::create_directories(folder / kRunningFolder, ec);
    if (!platform::saveAtomic(folder / kRunningFolder / (std::to_string(mark.startMs) + "-" + mark.token + ".run"), "").ok()) return false;
    // MG-5306: a send writes anyway, so here the run files of studios that have ended are removed; a stray name, a running
    // studio's file and a file that can't be removed stay.
    for (fs::directory_iterator it(folder / kRunningFolder, ec), end; !ec && it != end; it.increment(ec)) {
        const auto run = runFileName(pathToUtf8(it->path().filename()));
        if (!run || run->second == mark.token) continue;
        platform::NamedProcessLock probe(runningLockName(folder, run->second));
        if (probe.acquire(false)) {
            std::error_code gone;
            fs::remove(it->path(), gone);
        }
    }
    runningHere().emplace(name, std::move(mark));
    return true;
}

// MG-5284 T012 (FR-001, FR-009, FR-010, N1, N2, N9, V1 to V4): taking an answer for use, settling it and giving it back. One answer
// is named by its key and its own name `api-call-<n>[-k]` (V2). None of them sends, books, settles a cost or writes a record line.
namespace {
std::atomic<bool>& failTakeRename() {
    static std::atomic<bool> fail{false};
    return fail;
}
// The answer's own name, checked: `api-call-<n>[-k]` and nothing else; nullopt for anything else.
std::optional<AnswerName> ownName(const std::string& answer) {
    const auto a = answerName(answer + ".txt");
    if (!a || a->used || a->taken || stemOf(*a) != answer) return std::nullopt;
    return a;
}
fs::path answersDir(const fs::path& folder, const std::string& key) { return folder / "projects" / key / kAnswerFolder; }
}  // namespace

void failNextTakeRenameForTest() { failTakeRename() = true; }
namespace {
std::atomic<std::int64_t>& takeClock() {
    static std::atomic<std::int64_t> clock{0};
    return clock;
}
}  // namespace
void setTakeClockForTest(std::int64_t ms) { takeClock() = ms; }

TakeResult takeAnswer(const fs::path& folder, const std::string& key, const std::string& answer, std::int64_t* takenAt) {
    if (key.empty() || !ownName(answer)) return TakeResult::NotUnused;
    // N1: a studio that takes an answer counts as running from before the take, also when it never sends.
    if (!markStudioRunning(folder)) return TakeResult::NotMarked;
    std::int64_t markedAt = 0;
    {
        std::lock_guard<std::mutex> g(runningMutex());
        if (const auto it = runningHere().find(limitLockName(folder)); it != runningHere().end()) markedAt = it->second.startMs;
    }
    const fs::path dir = answersDir(folder, key), unused = dir / pathFromUtf8(answer + ".txt");
    std::error_code ec;
    if (!fs::is_regular_file(unused, ec)) return TakeResult::NotUnused;  // another window has it, or there is none
    // N9: the take time is in the name, the later of now and this studio's mark, so a clock set back does no harm. M1: and later than
    // any earlier take of this answer by this process, so a late give-back of an earlier take never meets a later one.
    static std::mutex lastMutex;
    static std::map<std::string, std::int64_t> lastTake;
    std::lock_guard<std::mutex> lastGuard(lastMutex);
    const std::string answerPath = pathToUtf8(unused);
    const std::int64_t clock = takeClock();
    std::int64_t at = std::max(clock != 0 ? clock : nowMs(), markedAt);
    if (const auto l = lastTake.find(answerPath); l != lastTake.end()) at = std::max(at, l->second + 1);
    fs::path taken = dir / pathFromUtf8(answer + "." + std::to_string(at) + ".taken.txt");
    while (fs::exists(taken, ec) && !ec) taken = dir / pathFromUtf8(answer + "." + std::to_string(++at) + ".taken.txt");
    if (failTakeRename().exchange(false)) return TakeResult::NotRenamed;
    fs::rename(unused, taken, ec);
    if (!ec) {
        lastTake[answerPath] = at;
        if (takenAt) *takenAt = at;
        if (const auto hook = afterTakeHook().load()) hook();  // T030: a test program's real stop after the take
        return TakeResult::Taken;
    }
    std::error_code look;
    return fs::exists(unused, look) || look ? TakeResult::NotRenamed : TakeResult::NotUnused;  // gone: another window took it
}

bool settleTaken(const fs::path& folder, const std::string& key, const std::string& answer, std::int64_t takenAt) {
    beforeMarkForTest();
    if (key.empty() || !ownName(answer)) return false;
    const fs::path dir = answersDir(folder, key), used = dir / pathFromUtf8(answer + ".used.txt");
    const auto taken = takenFileOf(dir, answer, takenAt);  // M1: only that take's file
    std::error_code ec;
    if (!taken || fs::exists(used, ec) || ec) return false;
    fs::rename(taken->first, used, ec);
    return !ec;
}

bool giveBackTaken(const fs::path& folder, const std::string& key, const std::string& answer, std::int64_t takenAt) {
    if (key.empty() || !ownName(answer)) return false;
    const fs::path dir = answersDir(folder, key), unused = dir / pathFromUtf8(answer + ".txt");
    const auto taken = takenFileOf(dir, answer, takenAt);  // M1: only that take's file
    std::error_code ec;
    if (!taken || fs::exists(unused, ec) || ec) return false;
    fs::rename(taken->first, unused, ec);
    return !ec;
}

bool giveBackFoundTaken(const fs::path& folder, const std::string& key, const std::string& answer) {
    if (key.empty() || !ownName(answer)) return false;
    const fs::path dir = answersDir(folder, key), unused = dir / pathFromUtf8(answer + ".txt");
    // First the file: the take time from its name (N9: without one it stays taken).
    const auto taken = takenFileOf(dir, answer);
    if (!taken || taken->second.takenAt < 0) return false;
    // A song with a folder is guarded by its lock (MG-5231); a new song's answer, or one whose record can't be read, by the rule of
    // ruling 508: every studio running at the take time, this one included (V1), has ended.
    // M2: a song with a folder only when at least one opening line can be read, none says `no_stored_song`, and no line is damaged
    // or from a newer version; a missing, empty or damaged record counts as a new song's.
    const auto log = readCalls(folder / "projects" / key / "calls.jsonl");
    bool songWithFolder = log.ok() && log.value().damaged.empty() && log.value().newer.empty(), anyOpen = false;
    if (songWithFolder)
        for (const auto& rec : log.value().records)
            if (rec.json["event"].asString() == "open") {
                anyOpen = true;
                if (rec.json["no_stored_song"].asBool(false)) songWithFolder = false;
            }
    songWithFolder = songWithFolder && anyOpen;
    if (!songWithFolder) {
        std::vector<fs::path> ended;  // read only: nothing is removed here
        const auto earliest = earliestRunningStart(folder, ended);
        if (!earliest || *earliest <= taken->second.takenAt) return false;
    }
    // Then exactly the file that was looked at.
    std::error_code ec;
    if (fs::exists(unused, ec) || ec) return false;
    fs::rename(taken->first, unused, ec);
    return !ec;
}

std::vector<GivenBack> giveBackNeverSent(const fs::path& folder, const std::string& projectId, bool windowWrites, std::chrono::milliseconds lockWait) {
    std::vector<GivenBack> out;
    if (!windowWrites) return out;  // a read-only window writes nothing
    const fs::path dir = folder / "projects" / projectKey(projectId), calls = dir / "calls.jsonl", journalFile = dir / "budget-journal.jsonl";
    std::error_code ec;
    if (!fs::exists(journalFile, ec) || ec) return out;  // nothing is held for this song
    // The limit lock: every send holds it from its reservation to its opening line, so no window is between its two writes now.
    platform::NamedProcessLock lock(limitLockName(folder));
    for (const auto end = std::chrono::steady_clock::now() + lockWait; !lock.acquire(false);) {
        if (lock.createFailed() || std::chrono::steady_clock::now() >= end) return out;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if (!fs::exists(calls, ec) || ec) return out;  // a missing record is a doubt
    const auto log = readCalls(calls);
    if (!log.ok() || !log.value().damaged.empty() || !log.value().newer.empty()) return out;
    std::string bytes;
    {
        std::ifstream in(journalFile, std::ios::binary);
        if (!in) return out;
        std::stringstream ss;
        ss << in.rdbuf();
        bytes = ss.str();
    }
    const auto details = journalRequestDetails(bytes);
    if (!details.ok() || details.value().damaged) return out;
    std::set<std::string> named, reservations;  // what any line of the record names
    for (const auto& [line, r] : log.value().records) {
        named.insert(r["id"].asString());
        if (r["reservation"].isString()) reservations.insert(r["reservation"].asString());
    }
    std::vector<JournalRequestDetail> never;
    for (const JournalRequestDetail& d : details.value().requests) {
        if (d.state != JournalRequestState::Dispatched || d.kind != "request" || !d.parent.empty()) continue;
        if (d.request.rfind("api-call-", 0) != 0 || named.count(d.request) != 0 || reservations.count(d.id) != 0) continue;
        if (answerOnDisk(dir / kAnswerFolder, d.request) != AnswerOnDisk::None) continue;
        never.push_back(d);
    }
    if (never.empty()) return out;  // MG-5306: running/ is read only when something could be given back
    std::vector<fs::path> ended;
    const auto earliest = earliestRunningStart(folder, ended);
    if (!earliest) return out;
    never.erase(std::remove_if(never.begin(), never.end(), [&](const JournalRequestDetail& d) {
                    const auto at = utcSeconds(d.reservedUtc);
                    return !at || (*at + 1) * 1000 > *earliest;  // not older than every running studio's start
                }), never.end());
    if (never.empty()) return out;
    auto journal = BudgetJournal::open(journalFile);
    if (!journal.ok()) return out;
    BudgetJournal j = std::move(journal).take();
    for (const JournalRequestDetail& d : never)
        if (j.settle(d.id, SettleOutcome::NotSent, 0, d.request).ok()) out.push_back({d.request, d.id, d.worstMicros, d.reservedUtc});
    if (!out.empty())  // only beside a settlement that was written; a file left there is looked at again
        for (const fs::path& p : ended) fs::remove(p, ec);
    return out;
}

void ApiVerbRoute::storeAnswer(const std::string& projectId, std::int64_t call, const std::string& id, const StructuredResponse& r,
                               const std::string& openKey, SendOutcome& out) {
    const fs::path dir = projectDir(projectId) / kAnswerFolder;
    std::error_code ec;
    fs::path file;
    for (int k = 1; k < 1000; ++k) {  // a file that is there is never replaced (FR-002)
        const std::string stem = id + (k == 1 ? std::string() : "-" + std::to_string(k));
        if (!fs::exists(dir / (stem + ".txt"), ec) && !fs::exists(dir / (stem + ".used.txt"), ec) && !ec && !takenThere(dir, stem)) {
            file = dir / (stem + ".txt");
            break;
        }
    }
    bool stored = false;
    if (!file.empty() && !std::exchange(o_.failAnswerWriteForTest, false) && !o_.failAnswerWritesForTest) {
        fs::create_directories(dir, ec);
        stored = writeTextAtomic(pathToUtf8(file), out.reply, false).ok();
    }
    if (stored) {
        out.answerFile = pathToGenericUtf8(file);
        out.answerStored = true;
    }
    // F1: the answer line says that an answer arrived for this call, and how; never its text or a path.
    const bool broken = r.failure.kind == FailureKind::Network || r.failure.kind == FailureKind::Timeout || r.failure.kind == FailureKind::Cancelled ||
                        r.failure.kind == FailureKind::ServerError || r.failure.kind == FailureKind::Overloaded;
    const std::string state = r.text.empty() && !broken ? "refused"
                              : (!r.ok || r.stopReason == StopReason::MaxTokens) ? "cut_off"  // an answer that came whole after a Cancel is whole
                                                                                   : "whole";
    Json a = Json::object();
    a["schema"] = kCallSchema;
    a["event"] = "answer";
    a["call"] = Json(call);
    a["id"] = id;
    a["state"] = state;
    a["stored"] = stored;
    a["sha256"] = sha256Hex(out.reply);
    a["bytes"] = Json(static_cast<std::int64_t>(out.reply.size()));
    a["at"] = Json(recordTime(o_));
    // Ruling 494: as every line about a call (ruling 367): a record that is gone or replaced is named, never begun anew. A failed
    // line changes nothing else; the answer stays in the window and in its file. MG-5228: and the line is kept.
    if (!addCallLine(projectDir(projectId) / "calls.jsonl", {openKey, a.dump()})) out.callRecordLost = true;
}

Result<std::int64_t> ApiVerbRoute::nextCallNumber(const std::string& projectId) const {
    std::int64_t n = 0;
    std::error_code ec;
    const fs::path projects = o_.folder / "projects";
    if (fs::is_directory(projects, ec)) {
        for (const auto& e : fs::directory_iterator(projects, ec))
            if (const auto log = readCalls(e.path() / "calls.jsonl"); !log.ok()) {
                // MG-4776, ruling 294: a record that can't be read may hold any request, so it is never taken for an empty one.
                return Result<std::int64_t>::fail("route.api.record_unreadable",
                                                  unreadableRecordText(e.path(), e.path().filename() == projectKey(projectId), log.error().code));
            } else {
                for (const auto& rec : log.value().records) n = std::max(n, rec.json["call"].asInt());
                for (const auto* lines : {&log.value().damaged, &log.value().newer})  // MG-4776
                    for (const auto& line : *lines) n = std::max(n, callNumberIn(line.text));
                // T065 (RECHECK c 6): a request the journal names but the record doesn't list keeps its number.
                std::ifstream jin(e.path() / "budget-journal.jsonl", std::ios::binary);
                std::stringstream bytes;
                if (jin) bytes << jin.rdbuf();
                if (const auto details = journalRequestDetails(bytes.str()); jin && details.ok())
                    for (const JournalRequestDetail& d : details.value().requests)
                        if (d.request.rfind("api-call-", 0) == 0) n = std::max(n, callNumberIn(d.request));
            }
    }
    return n + 1;
}

std::optional<CostRecordProblem> ApiVerbRoute::costRecordProblem(const std::string& projectId) const { return checkCostRecords(projectId, nullptr); }

std::optional<CostRecordProblem> ApiVerbRoute::checkCostRecords(const std::string& projectId, std::int64_t* elsewhere) const {
    const std::string song = projectKey(projectId);
    bool listed = true;
    const auto records = costRecords(o_, song, listed);
    if (!listed)  // never counts the other journals as zero (MG-4716 FR-008)
        return CostRecordProblem{bad("route.api.limit_unreadable", "The Claude API is not used: the folder " + pathToUtf8(fs::path(o_.folder / "projects").make_preferred()) +
                                                                            " with the cost records of the songs can't be read, so it is not known how much of the cost limit is "
                                                                            "left. Close other programs that may be using it and try again. Nothing was sent."),
                                 {}};
    std::int64_t sum = 0;
    for (const auto& record : records) {
        JournalLook read;
        const guard::Look l = lookAtCostRecord(o_, record, &read);
        if (l.usable()) {
            if (record.song == song) continue;  // its own amounts are counted when it books
            if (read.bookedMicros > INT64_C(4000000000000000000) - sum)
                return CostRecordProblem{bad("route.api.limit_unreadable", "the budget journals hold more than can be counted; nothing was sent"), {}};
            sum += read.bookedMicros;
            continue;
        }
        const std::string what = record.song.empty() ? "the shared cost record of earlier versions"
                                 : record.song == song ? "the cost record of this song" : "the cost record of another song";
        // Without the decisions nobody knows what the record was started with: no amount is named and no new record is offered.
        if (const Decided decided = decidedAbout(record); !decided.readable)
            return CostRecordProblem{bad(record.song == song ? "route.api.cost_record" : "route.api.limit_unreadable", decisionsUnreadable(record, what, decided.reason)), {}};
        const StillKnown known = stillKnown(o_, record);
        return CostRecordProblem{
            bad(record.song == song ? "route.api.cost_record" : "route.api.limit_unreadable",
                "The Claude API is not used: " + guard::sentence(l, record.file, what) +
                    ", so it is not known how much of the cost limit is left. Nothing was sent. Put the file back if you have a copy, or start a new "
                    "cost record in its place: its earlier calls that are still known, " + usd(known.micros) + ", then count against the limit" +
                    (known.lost.empty() ? std::string() : "; " + known.lost) + ". The records of the other songs stay as they are."),
            record.file};
    }
    if (elsewhere) *elsewhere = sum;
    return std::nullopt;
}

bool ApiVerbRoute::takeLimitLock(std::optional<platform::NamedProcessLock>& lock) const {
    lock.emplace(limitLockName(o_.folder));
    for (const auto end = std::chrono::steady_clock::now() + o_.limitLockWait; !lock->acquire(false);) {
        if (lock->createFailed() || std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return true;
}

Status ApiVerbRoute::startNewCostRecord(const fs::path& file) {
    // Under the limit lock: no send counts meanwhile, and a second program looks again and finds the new record.
    std::optional<platform::NamedProcessLock> lock;
    if (!takeLimitLock(lock)) return bad("route.api.cost_record", "another program is sending or is starting a new cost record; try again");
    bool listed = true;
    const auto records = costRecords(o_, {}, listed);
    const auto record = std::find_if(records.begin(), records.end(), [&](const CostRecord& r) { return r.file == file; });
    if (record == records.end()) return bad("route.api.cost_record", "this cost record is not one of the Claude API's; nothing was changed");
    const guard::Look l = lookAtCostRecord(o_, *record);
    if (l.usable()) return okStatus();  // it was put back meanwhile: it counts
    const Decided earlier = decidedAbout(*record);
    if (!earlier.readable) return bad("route.api.cost_record", decisionsUnreadable(*record, "the cost record", earlier.reason));
    const StillKnown known = stillKnown(o_, *record);
    const bool there = l.state != guard::State::Gone;
    if (auto s = guard::recordDecision(file, "start_new_cost_record",
                                       Json(JsonObject{{"file_was", there ? "unreadable" : "missing"}, {"reason", l.reason}, {"booked_micros", known.micros},
                                                       {"no_longer_counted", known.lost}}),
                                       decisionTime(o_, callsOf(o_, *record), earlier));
        !s.ok())
        return s;
    if (there)
        if (auto kept = guard::keepAside(file); !kept.ok()) return kept.error();
    auto made = BudgetJournal::create(file, journalHeader(), {{kPot, known.micros}});
    if (!made.ok() && made.error().code != "journal.exists") return made.error();  // exists: a second program was faster
    return okStatus();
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

SendOutcome ApiVerbRoute::send(const std::string& projectId, const std::string& text, const SongContent& content, bool songStored,
                               std::function<Status()> lastCheck, const RequestFacts& facts) {
    return sendImpl(projectId, text, content, nullptr, songStored, std::move(lastCheck), &facts);
}

SendOutcome ApiVerbRoute::send(const std::string& projectId, const std::string& text, const SongContent& content, const Payer& asked, bool songStored,
                               std::function<Status()> lastCheck, const RequestFacts& facts) {
    return sendImpl(projectId, text, content, nullptr, songStored, std::move(lastCheck), &facts, &asked);
}

SendOutcome ApiVerbRoute::resend(const std::string& projectId, const std::string& callId, const std::string& resendKey,
                                 const std::string& text, const SongContent& content) {
    const Resend r{callId, resendKey};
    // MG-5284 (third reading, low point): the resend carries the facts of the first opening line of the call it resends, so its
    // answer can be applied as well; none there, none here.
    std::optional<RequestFacts> facts;
    if (const auto log = readCalls(projectDir(projectId) / "calls.jsonl"); log.ok())
        for (const auto& rec : log.value().records)
            if (rec.json["event"].asString() == "open" && rec.json["id"].asString() == callId) {
                facts = readRequestFacts(rec.json);
                break;
            }
    return sendImpl(projectId, text, content, &r, true, {}, facts ? &*facts : nullptr);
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
std::optional<std::pair<std::string, std::string>> resendRefusal(const fs::path& folder, const fs::path& calls, const std::string& callId,
                                                                  const std::string& key) {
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
    // MG-5231 FR-015: a kill between the answer's file and its answer line leaves the call open with its paid answer on disk.
    if (open && !closed) {
        const AnswerOnDisk a = answerOnDisk(calls.parent_path() / kAnswerFolder, callId);
        if (a == AnswerOnDisk::Unknown)
            return std::make_pair(std::string("route.api.resend_answers_unreadable"),
                                  "the folder of this song's Claude API answers can't be read, so call " + callId +
                                      " may have been answered already; nothing was sent");
        if (a == AnswerOnDisk::Found)
            return std::make_pair(std::string("route.api.resend_answered"),
                                  "an answer of call " + callId + " is stored in this song's answers folder, so it is not sent again; nothing was sent");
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
    // Reader 5 (MG-4776 FR-004): the record of its costs is read too. An older copy of calls.jsonl, or a closing line that failed
    // after the answer, leaves the call open here although its cost entry shows how it ended: then no resend.
    if (const auto path = journalPathFor(folder, o)) {
        std::error_code je;
        const bool there = fs::exists(*path, je);
        std::optional<JournalDetails> details;
        if (there) {
            std::ifstream jin(*path, std::ios::binary);
            std::stringstream bytes;
            if (jin) bytes << jin.rdbuf();
            if (auto d = journalRequestDetails(bytes.str()); jin && d.ok()) details = std::move(d).take();
        }
        if (je || (there && !details))
            return std::make_pair(std::string("route.api.resend_record_damaged"),
                                  "the record of this song's costs can't be read, so call " + callId + " can't be checked; nothing was sent");
        if (details)
            for (const JournalRequestDetail& d : details->requests)
                if (d.id == o["reservation"].asString() && (d.request.rfind("api-call-", 0) != 0 || d.request == callId) &&
                    (d.state == JournalRequestState::Charged || d.state == JournalRequestState::RateLimited ||
                     d.state == JournalRequestState::SpendRefused || d.state == JournalRequestState::NotSent))
                    return std::make_pair(std::string("route.api.resend_not_uncertain"),
                                          "the record of this song's costs shows that call " + callId +
                                              " ended (answered, charged or not sent); check your Claude account; nothing was sent");
    }
    return std::nullopt;
}
}  // namespace

SendOutcome ApiVerbRoute::sendImpl(const std::string& projectId, const std::string& text, const SongContent& content, const Resend* resend,
                                   bool songStored, std::function<Status()> lastCheck, const RequestFacts* facts, const Payer* askedPayer) {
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
    if (const auto no = keptRecordProblem()) return refuse(no->code, no->message);  // MG-5228: before anything is read, asked or booked
    // MG-1364: the resend checks read the record while this route is busy, so two resends of one key cannot both pass.
    const fs::path calls = projectDir(projectId) / "calls.jsonl";
    if (const int m = recordMissing(projectDir(projectId)); m != 0)
        return refuse("route.api.record_missing", missingRecordText(pathToUtf8(calls), m >= 2, m == 3));  // ruling 451: 3 = empty record
    if (resend)
        if (const auto no = resendRefusal(o_.folder, calls, resend->callId, resend->key)) return refuse(no->first, no->second);

    if (const auto no = privateRefusal(content)) return refuse(no->code, no->message);  // MG-4338
    if (const auto no = privateTextRefusal({text})) return refuse(no->code, no->message);
    // MG-4314: a text that is too long is refused before the consent, the reservation and the call record.
    if (const auto refusal = refusalBeforeSend(text)) return refuse(refusal->code, refusal->message);
    // MG-4337: read once. This account's consent is compared, and only its key goes to the provider.
    const auto payer = payerNow();
    if (!payer.ok()) return refuse(payer.error().code, payer.error().message);
    if (askedPayer && payer.value() != *askedPayer) return refuse(kAccountChanged, kAccountChangedText);
    if (!consentCovers(projectId, payer.value()))
        return refuse("route.api.consent_required", "the Claude API is not allowed for this song with model " + o_.model + " and this cap; nothing was sent");
    auto pv = preview(text);
    if (!pv.ok()) return refuse(pv.error().code, pv.error().message);
    // MG-5231 FR-005: an answer that can't be kept is not paid for.
    if (const auto no = answerPlaceProblem(projectId)) return refuse(no->code, no->message);

    StructuredRequest req = requestFor(o_, text, content);
    bool heldBack = false;  // MG-4805: the last question refused, so nothing left, also when a Cancel came meanwhile
    if (lastCheck)
        req.lastCheck = [&heldBack, ask = std::move(lastCheck)] {
            const Status st = ask();
            heldBack = !st.ok();
            return st;
        };
    if (const auto no = refusedAtLast(req)) return refuse(no->code, no->message);  // MG-4740; after the reset above, so its Cancel counts
    if (const auto changed = payerProblem(payer.value())) return refuse(changed->code, changed->message);
    struct KeyOfThisSend {
        std::shared_ptr<SendKey> held;
        ~KeyOfThisSend() {
            if (held) held->clear();
        }
    } keyOfThisSend;
    if (payer.value() && o_.sendKey) {
        if (!o_.sendKey->hold(payer.value()->key)) return refuse("route.api.busy", "another send of the Claude API route is running; nothing was sent");
        keyOfThisSend.held = o_.sendKey;
    }

    // The budget reservation (MG-1079): header caps are wide; the current cap applies through potCapMicros.
    // MG-4716: each project books in its own journal; the shared journal of earlier versions is only read. The cost limit stays
    // studio-wide (OD-1): under one named lock, what every other journal holds and spent is taken off the cap first.
    std::optional<platform::NamedProcessLock> limitLock;
    if (!takeLimitLock(limitLock))
        return refuse("journal.lock_timeout", "the studio's cost limit lock was not free in time (another studio window may be sending); nothing was sent");
    // MG-4833: every record counts, or nothing is sent.
    std::int64_t spentElsewhere = 0;
    if (const auto no = checkCostRecords(projectId, &spentElsewhere)) return refuse(no->error.code, no->error.message);
    // A request that cannot fit the room left by the other journals is refused before this project's journal is made.
    if (pv.value().worstMicros > std::max<std::int64_t>(0, o_.capMicros - spentElsewhere))
        return refuse("journal.over_pot", "this request does not fit the cost limit left by the other songs' budget journals; nothing was sent");
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    // MG-4833: made only while nothing shows an earlier one; when another program takes it away after the look, this is refused.
    JournalOptions newJournal;
    newJournal.failNextAppend = std::exchange(o_.failNewCostRecordForTest, platform::AppendFault::None);
    const CostRecord own{projectDir(projectId) / "budget-journal.jsonl", projectKey(projectId)};
    auto journal = lookAtCostRecord(o_, own).state == guard::State::Never ? BudgetJournal::openOrCreate(own.file, journalHeader(), {}, newJournal) : BudgetJournal::open(own.file);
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
    markStudioRunning(o_.folder);  // MG-5277 (ruling 495): before any reservation of this process here; a refused send marks nothing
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
        rl["at"] = Json(recordTime(o_));
        // MG-4776: checked again under the record's lock; another window may have used the key since the check above.
        auto s = appendRecordLine(calls, [&]() -> Result<std::string> {
            if (const auto no = resendRefusal(o_.folder, calls, resend->callId, resend->key)) return bad(no->first, no->second);
            return rl.dump();
        });
        if (!s.ok()) {
            (void)j.settle(reservation.value(), SettleOutcome::NotSent, 0, id);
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
    open["reservation"] = reservation.value();
    open["worst_micros"] = Json(pv.value().worstMicros);
    open["journal"] = "project";  // MG-4716: the reservation is in this project's journal (no field: the shared journal)
    if (!songStored) open["no_stored_song"] = true;  // ruling 450: listed at every opening of any song until settled
    if (facts) writeRequestFacts(open, *facts);      // MG-5284 (FR-004)
    // MG-5240: never before the last decision about this record (decisionTime), or the call would count as one that it started with.
    open["at"] = Json(std::max(recordTime(o_), decidedAbout(own).at));
    if (auto s = appendRecordLine(calls, open.dump()); !s.ok()) {  // MG-4776: on a fresh line after a cut-off one
        (void)j.settle(reservation.value(), SettleOutcome::NotSent, 0, id);
        return refuse("route.api.record_unwritable", "the call record could not be written (" + s.error().code + "); nothing was sent");
    }

    // J4716b N2: the send never holds the limit lock. MG-4776: it is held until the open line is written, so that another window
    // counts the reservation and never takes the same call number.
    limitLock.reset();

    out.callRecordId = id;
    out.providerCalled = true;
    const StructuredResponse r = provider_->send(req);  // exactly one call; never repeated here
    out.recordedExchange = r.recordedExchange;
    out.usage = r.usage;
    // MG-4260: also what came with a failure, before a cancel, or in a reply that the chain refused. Shown, never recorded.
    out.reply = r.text.empty() ? r.refusedText : r.text;
    if (!out.reply.empty()) storeAnswer(projectId, call, id, r, open["resend_key"].asString(), out);  // MG-5231: before the settle, the closing line and the return
    if (o_.afterAnswerStoredForTest) o_.afterAnswerStoredForTest();
    SettleOutcome settle = SettleOutcome::Uncertain;
    std::int64_t charge = 0;
    std::optional<std::int64_t> booked;  // what is booked as spent; empty: the reservation stays
    if (r.usage.reported) {
        // MG-4969: the name in the answer decides, whether a model was pinned or not. Without a price for that model, or without a
        // name (only a mock need not give one), the cost is unknown and the reservation stays.
        const bool unnamed = r.model.empty() && (!provider_->isMock() || answeredByOtherModel(r));
        const CostEstimate c = estimateCost(r.usage, o_.prices, unnamed ? std::string() : billedModel(o_.prices, o_.model, r.model));
        if (c.known && ceilMicros(c.amount) >= 0) out.costMicros = ceilMicros(c.amount);
        // Not known: the reservation counts, or what the counts cost when that is more: at the price asked for or the one of the answer.
        booked = out.costMicros;
        if (!booked)
            for (const std::string& name : {o_.model, billedModel(o_.prices, o_.model, r.model)})
                if (const CostEstimate counts = bookedCostOf(r.usage, o_.prices, name);
                    counts.known && ceilMicros(counts.amount) > std::max(pv.value().worstMicros, booked.value_or(0)))
                    booked = ceilMicros(counts.amount);
    } else if (const CostEstimate more = worstCaseOfAnswer(preflightEstimate(req, o_.prices, o_.model), r.usage, o_.prices, o_.model, r.model).estimate.cost;
               more.known && ceilMicros(more.amount) > pv.value().worstMicros) {
        booked = ceilMicros(more.amount);  // MG-5240, MG-5268: a count that could be read, or a dearer model's price, is above the reservation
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
    // MG-4805: a Cancel while the request waited, or right after the last question: the connection says itself that nothing left.
    const bool nothingLeft = !r.ok && !r.usage.reported && failedBeforeSending(r.failure);
    out.requestLeft = !nothingLeft && !heldBack;  // MG-4784
    const bool endsCancelled = !heldBack && cancelled_ && (!stoppedBySettings || (!r.ok && r.failure.kind == FailureKind::Cancelled));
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
        settle = nothingLeft ? SettleOutcome::NotSent : SettleOutcome::Uncertain;  // else it may have reached the provider: held, never resent
    } else if (r.ok && r.stopReason == StopReason::MaxTokens) {
        // MG-4048 x MG-4131: a reply cut at the output limit was received and paid for, but it is not used (the words of
        // MG-4205); the call record keeps its code, usage and served model, and nothing is sent again.
        out.outcome = "failed";
        out.failureCode = "route.api.reply_cut_off";
        out.failureText = "the AI reply was cut at the output limit and was not used; nothing was sent again";
        if (booked) {
            settle = SettleOutcome::Charged;
            charge = *booked;
        }
    } else if (r.ok) {
        out.ok = true;
        out.outcome = "ok";
        if (booked) {
            settle = SettleOutcome::Charged;
            charge = *booked;
        }
    } else {
        out.failureCode = r.failure.code.empty() ? std::string("ai.provider.failed") : r.failure.code;
        out.failureText = r.failure.message;
        settle = settleFor(r.failure);
        const bool spendRefused = r.failure.kind == FailureKind::SpendLimit;  // MG-5240: stops the verbs, also when its cost stays held
        // MG-4131: a reply the chain refused after it arrived (response.*, provider.malformed) was paid for: booked as
        // charged when its cost is known, not as uncertain.
        // MG-4969: and so was the answer of another model. MG-4842: and one that the AI declined, with its use.
        const bool declined = r.failure.kind == FailureKind::Refusal && r.usage.reported;
        if ((out.failureCode.rfind("response.", 0) == 0 || out.failureCode == "provider.malformed" || answeredByOtherModel(r) || declined) && booked) {
            settle = SettleOutcome::Charged;
            charge = *booked;
        }
        // MG-4260 FR-032 (converge T065): a setting retired the route with its reason (Offline, Local only, a host taken off
        // the list), and the call then ended as a failure of its own, for example MG-4227's watch aborting it
        // (net.uncertain_delivery): the window names the setting, with the transport's words after it. Booked as before.
        std::string why;
        if (stoppedBySettings && !spendRefused) {
            std::lock_guard<std::mutex> l(m_);
            why = retiredWhy_;
        }
        if (!why.empty()) {
            out.cancelled = true;
            out.outcome = "cancelled";
            out.failureText = r.failure.message.empty() ? why : why + " (" + out.failureCode + ": " + r.failure.message + ")";
            out.failureCode = "route.api.stopped_by_settings";
        } else if (spendRefused) {
            out.outcome = "spend_refused";
            std::lock_guard<std::mutex> l(m_);
            stopped_ = true;
            stopReason_ = out.failureCode + " on " + id;
        } else {
            out.outcome = "failed";
        }
    }
    // MG-4969: once for every way above. Usage means that an answer came and was paid for, so it counts, whatever became of it:
    // what it cost when that is more than the reservation, else the reservation.
    if (r.usage.reported && namesTokens(r.usage)) {
        if (settle == SettleOutcome::NotSent || settle == SettleOutcome::RateLimited || settle == SettleOutcome::SpendRefused) settle = SettleOutcome::Uncertain;
    }
    if (settle == SettleOutcome::Uncertain && booked && *booked > pv.value().worstMicros) {
        settle = SettleOutcome::Charged;
        charge = *booked;
    }
    (void)j.settle(reservation.value(), settle, charge, id);  // MG-4833: never the booking of another call with the same reservation name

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
    const bool more = booked && !out.costMicros && settle == SettleOutcome::Charged;  // MG-4969: at least this much; the cost isn't known
    close["cost_micros"] = out.costMicros ? Json(*out.costMicros) : more ? Json(*booked) : Json();
    if (more) close["cost_unknown"] = true;
    close["request_id"] = r.requestId;
    close["at"] = Json(recordTime(o_));
    if (std::exchange(failNextClose_, false)) return out;  // a test's stop of the program before the closing line
    // MG-5228: a closing line that can't be saved is said, kept and saved before the next send; until then the call stays open.
    if (!addCallLine(calls, {open["resend_key"].asString(), close.dump()})) out.callRecordLost = true;
    return out;
}

}  // namespace mg::ai::apiroute
