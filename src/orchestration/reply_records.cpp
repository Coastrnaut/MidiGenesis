// MG-4907: see include/midigenesis/orchestration/reply_records.h.
#include "midigenesis/orchestration/reply_records.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <string_view>
#include <system_error>
#include <tuple>

#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/text.h"
#include "midigenesis/orchestration/role.h"

namespace mg::orch {
namespace fs = std::filesystem;
namespace fac = mg::ai::factory;

namespace {

constexpr std::size_t kMaxFile = std::size_t{256} << 20;
constexpr std::size_t kMaxName = 60;
constexpr const char* kUnknown = "unknown";
constexpr const char* kNotReported = "not reported";

std::string plainName(const std::string& s) { return text::cutBetweenLetters(text::oneLine(s), kMaxName); }

std::int64_t visibleLetters(std::string_view s) {
    if (s.find_first_not_of(" \t\r\n") == std::string_view::npos) return 0;
    return static_cast<std::int64_t>(std::count_if(s.begin(), s.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
}

// The whole flat note entries ({"pitch": n, "start": n, "duration": n, ...}) in a JSON text that may stop anywhere.
int noteEntries(const std::string& s) {
    struct Open {
        std::size_t at;
        bool flat;
    };
    std::vector<Open> open;
    bool inString = false;
    int notes = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (inString) {
            if (c == '\\') ++i;
            else if (c == '"') inString = false;
        } else if (c == '"') {
            inString = !open.empty();  // words before the JSON may hold a single quotation mark
        } else if (c == '{') {
            if (!open.empty()) open.back().flat = false;
            open.push_back({i, true});
        } else if (c == '}' && !open.empty()) {
            const Open o = open.back();
            open.pop_back();
            if (!o.flat) continue;
            const auto entry = Json::parse(s.substr(o.at, i - o.at + 1));
            if (!entry.ok()) continue;
            const Json& n = entry.value();
            if (n["pitch"].isInt() && n["start"].isInt() && n["duration"].isInt()) ++notes;
        }
    }
    return notes;
}

// nullopt: a form that has no note entries (a chart, a plan), or tool calls of which only the number is known.
std::optional<int> wholeNotes(const std::string& text, const std::vector<ai::ToolCall>* calls, std::int64_t toolCalls) {
    if (!calls && toolCalls > 0) return std::nullopt;
    int notes = 0;
    if (visibleLetters(text) > 0) {
        std::size_t first = text.find_first_not_of(" \t\r\n");
        if (text.compare(first, 3, "```") == 0) {  // a fence line before the JSON
            const std::size_t line = text.find('\n', first);
            first = line == std::string::npos ? first : text.find_first_not_of(" \t\r\n", line);
        }
        const bool json = first != std::string::npos && (text[first] == '{' || text[first] == '[');
        if (!json && text.find("\"pitch\"") == std::string::npos) return std::nullopt;
        notes = noteEntries(text);
    }
    if (calls)
        for (const auto& c : *calls) notes += noteEntries(c.input.dump());
    return notes;
}

std::string stopName(const std::string& raw) {  // the spellings of local servers read as Claude's
    if (raw == "length") return "max_tokens";
    if (raw == "content_filter") return "refusal";
    return raw;
}
bool cutOffStop(const std::string& stop) { return stop == "max_tokens" || stop == "model_context_window_exceeded"; }

constexpr const char* kUncertain = "uncertain";

// Ruling 589: the request was on its way, and its record doesn't say whether it arrived or how it ended. An answer with an error status
// is an answer. The stops of a tool loop (`tool.`) come after answers. Kinds: as possiblyProcessed() in resilience.cpp. A
// batch item that the provider reports as canceled or expired did not arrive in doubt: the provider says that it did not process it.
bool uncertainEnd(const Json& line) {
    if (line["ok"].asBool(false) || line["failed_before_sending"].asBool(false) || line["http_status"].asInt(0) >= 400) return false;
    const std::string code = line["failure_code"].asString(), kind = line["failure_kind"].asString();
    if (ai::cliEndUnknown(code) || code == "provider.stream_idle" || code.rfind("stream.", 0) == 0) return true;
    if (code.rfind("tool.", 0) == 0 || ai::sentButNotProcessed(code)) return false;
    for (const auto k : {ai::FailureKind::Timeout, ai::FailureKind::Network, ai::FailureKind::Cancelled})
        if (kind == ai::failureKindName(k)) return true;
    return false;
}

struct Judged {
    ReplyFacts facts;
    bool known = true, notesKnown = true, reasoningKnown = true;
};

Judged judge(const Json& line, bool musicRefused) {
    Judged j;
    ReplyFacts& f = j.facts;
    const bool ok = line["ok"].asBool(false);
    const std::string code = line["failure_code"].asString();
    const bool noAnswer = code == "response.truncated" || code == "response.empty";
    const bool toolStop = code.rfind("tool.", 0) == 0;  // the loop's own limit: the answers came
    const std::int64_t failureStatus = line["http_status"].asInt(0), toolCalls = line["tool_calls"].asInt(0);
    f.role = plainName(line["role"].asString());
    f.stopReason = stopName(line["stop_reason"].asString());
    if (code == "response.truncated" && !cutOffStop(f.stopReason)) f.stopReason = "max_tokens";
    if (line["failure_kind"].asString() == ai::failureKindName(ai::FailureKind::Refusal)) f.stopReason = "refusal";
    f.httpStatus = failureStatus > 0 ? static_cast<int>(failureStatus) : ok || noAnswer || toolStop || !f.stopReason.empty() ? 200 : 0;
    f.toolCall = toolCalls > 0;
    f.usageReported = line["usage_reported"].asBool(false);
    f.outputTokens = line["output_tokens"].asInt(0);
    f.reasoningTokens = line["reasoning_tokens"].asInt(0);
    j.reasoningKnown = line["reasoning_reported"].asBool(false) || f.reasoningTokens > 0;
    if (line["visible_chars"].isInt()) f.visibleChars = line["visible_chars"].asInt();
    else if (!noAnswer && !f.toolCall) {
        j.known = f.httpStatus != 200 || f.stopReason == "refusal";  // those delivered nothing, whatever the length
        f.visibleChars = 1;                                          // so that the length alone doesn't say "no answer"
    }
    if (line["notes_parsed"].isInt()) f.parseableNotes = static_cast<int>(line["notes_parsed"].asInt());
    else j.notesKnown = false;
    if (line["candidates"].isInt()) f.candidateCount = static_cast<int>(line["candidates"].asInt());
    f.musicValid = !musicRefused && (ok || noAnswer || toolStop);
    if (f.role == "plan") f.material = InterruptedMaterial::Plan;
    else if (f.toolCall) f.material = InterruptedMaterial::RoleToolCall;
    else if (!f.role.empty() && j.known && f.visibleChars > 0) f.material = InterruptedMaterial::RoleAnswer;
    else if (!f.role.empty() && line["tools_offered"].isInt() && line["tools_offered"].asInt() == 0) f.material = InterruptedMaterial::RoleAnswer;
    else f.material = InterruptedMaterial::Unknown;
    return j;
}

Json diagnosisOf(const Judged& j) {
    const RoleDiagnosis d = diagnoseReply(j.facts);
    Json out = roleDiagnosisToJson(d);
    const bool part = d.status == DeliveryStatus::DeliveredPartial;
    if (!j.known) out["status"] = std::string(kUnknown);
    if (!j.known || (part && !j.notesKnown)) out["recoverable_notes"] = std::string(kUnknown);
    if (!j.known || (!j.notesKnown && (part || d.status == DeliveryStatus::Delivered))) out["recovered_notes"] = std::string(kUnknown);
    if (j.facts.usageReported && !j.reasoningKnown) out["reasoning_tokens"] = std::string(kNotReported);
    return out;
}

ReplyRow rowOf(const Json& line, bool musicRefused, std::string id, std::string lineage) {
    const Judged j = judge(line, musicRefused);
    ReplyRow row;
    row.id = std::move(id);
    row.lineage = std::move(lineage);
    row.facts = j.facts;
    row.facts.lineageId = row.lineage;
    row.known = j.known;
    row.diagnosis = diagnosisOf(j);
    return row;
}

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, kMaxFile);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

// An attempt record of the song factory as a line for judge().
Json factoryLine(const Json& rec) {
    const std::string state = rec["state"].asString(), cls = rec["class"].asString(), stop = rec["stop_reason"].asString();
    const bool text = rec["reply_sha256"].isString();
    Json l = Json::object();
    l["role"] = std::string("song");
    l["usage_reported"] = rec["usage"]["reported"].asBool(false);
    l["output_tokens"] = rec["usage"]["output_tokens"].asInt(0);
    l["reasoning_reported"] = rec["usage"]["reasoning_tokens"].isInt();
    l["reasoning_tokens"] = rec["usage"]["reasoning_tokens"].asInt(0);
    l["tools_offered"] = 0;
    l["ok"] = true;
    l["stop_reason"] = std::string("end_turn");
    if (cls == "refused_by_model" || cls == "safety_stop") {
        l["stop_reason"] = std::string("refusal");
    } else if (cls == "limit_reached" || cls == "continued" || cls == "safety_retry_limit_reached" || (cls == "truncated" && cutOffStop(stop))) {
        l["stop_reason"] = cutOffStop(stop) ? stop : std::string("max_tokens");
        l["visible_chars"] = text ? 1 : 0;
    } else if (cls == "truncated") {
        // no end was reported, so the reply may be cut off: whether it is whole stays unknown
    } else if (cls == "malformed") {
        l["visible_chars"] = 0;
    } else if (state == "replied" || cls == "ok" || cls == "safety_retried") {
        l["visible_chars"] = 1;
    } else {
        l["ok"] = false;
        l["stop_reason"] = std::string();
        l["http_status"] = rec["failure"]["http_status"].asInt(0);
    }
    return l;
}

Result<RunReplies> factoryReplies(const fs::path& dir, const Json& pin) {
    RunReplies out;
    out.factory = true;
    if (pin["cells"].isArray())
        for (const auto& c : pin["cells"].asArray()) out.songs.emplace_back(static_cast<int>(c["number"].asInt()), plainName(c["title"].asString()));
    for (const auto& started : fac::startedWithoutFolder(dir)) out.withoutEnd.push_back({started.first, started.second, "", "", ""});
    std::error_code ec;
    if (fs::exists(dir / "cells", ec))
        for (const auto& c : fs::directory_iterator(dir / "cells", ec))
            for (const auto& a : fs::directory_iterator(c.path(), ec)) {
                const std::string name = pathToUtf8(a.path().filename());
                if (name.rfind("attempt-", 0) != 0) continue;
                const int song = std::atoi(pathToUtf8(c.path().filename()).c_str()), attempt = std::atoi(name.c_str() + 8);
                const auto rec = loadJson(a.path() / "record.json");
                const Json r = rec && rec->isObject() ? *rec : Json::object();
                const std::string state = r["state"].asString(), cls = r["class"].asString(), code = r["code"].asString();
                if (r["mock"].asBool(false)) out.mock = true;
                if (state.empty() || state == "pending" || state == "sending" || state == "uncertain" || (state == "failed" && ai::cliEndUnknown(code))) {
                    out.withoutEnd.push_back({song, attempt, "", "", plainName(code)});
                    continue;
                }
                // refused: the service said no (a limit), or the program did before anything was sent
                if (state == "refused" && cls != "rate_limit" && (cls != "spend" || code == "cli.login")) {
                    ++out.neverSent;
                    continue;
                }
                const std::string key = "song " + std::to_string(song);
                ReplyRow row = rowOf(factoryLine(r), false, key + " attempt " + std::to_string(attempt), key);
                row.song = song;
                row.attempt = attempt;
                out.rows.push_back(std::move(row));
            }
    if (ec) return Result<RunReplies>::fail("replies.folder", "the songs of this run can't be listed: " + ec.message());
    std::sort(out.withoutEnd.begin(), out.withoutEnd.end(), [](const OpenRequest& a, const OpenRequest& b) { return std::tie(a.song, a.attempt) < std::tie(b.song, b.attempt); });
    std::sort(out.rows.begin(), out.rows.end(), [](const ReplyRow& a, const ReplyRow& b) { return std::tie(a.song, a.attempt) < std::tie(b.song, b.attempt); });
    return out;
}

struct Brief {
    std::string name, status;  // reached | no_candidate | not_sent
    std::vector<const ReplyRow*> rows;
};
std::vector<Brief> briefsOf(const RunReplies& run) {
    std::vector<Brief> out;
    if (!run.factory) {
        Brief b{run.run, run.planFailed ? "no_candidate" : run.rows.empty() && run.withoutEnd.empty() ? "not_sent" : "reached", {}};
        for (const auto& r : run.rows) b.rows.push_back(&r);
        out.push_back(std::move(b));
        return out;
    }
    std::set<int> open;
    for (const auto& o : run.withoutEnd) open.insert(o.song);
    for (const auto& song : run.songs) {
        Brief b{run.run + " song " + std::to_string(song.first), "", {}};
        for (const auto& r : run.rows)
            if (r.song == song.first) b.rows.push_back(&r);
        b.status = b.rows.empty() && !open.count(song.first) ? "not_sent" : "reached";
        out.push_back(std::move(b));
    }
    return out;
}

// MG-2871's batch report, with the replies that nobody can judge moved from their status to "unknown".
Json batchOf(const std::vector<RunReplies>& runs) {
    std::vector<BriefOutcome> outcomes;
    std::vector<Brief> briefs;
    for (const auto& run : runs)
        for (auto& b : briefsOf(run)) {
            BriefOutcome o;
            o.briefId = b.name;
            o.routeOkPlan = b.status == "reached";
            for (const auto* r : b.rows) o.reached.push_back(r->facts);
            outcomes.push_back(std::move(o));
            briefs.push_back(std::move(b));
        }
    const Json report = batchReport(outcomes);
    std::map<std::string, std::int64_t> totals;
    for (const char* k : {"delivered", "delivered_partial", "no_answer", "no_viable_candidate", "no_candidate"}) totals[k] = report["totals"][k].asInt();
    totals[kUnknown] = 0;
    totals["not_sent"] = 0;
    Json list = Json::array();
    for (std::size_t i = 0; i < briefs.size(); ++i) {
        const Json& from = report["briefs"].asArray()[i];
        Json e = Json::object(), roles = Json::array();
        e["brief"] = briefs[i].name;
        e["status"] = briefs[i].status;
        if (briefs[i].status == "not_sent") {
            --totals["no_candidate"];
            ++totals["not_sent"];
        }
        const auto& judged = from["roles"].asArray();
        for (std::size_t k = 0; k < judged.size(); ++k) {
            Json r = judged[k];
            if (!briefs[i].rows[k]->known) {
                --totals[r["status"].asString()];
                ++totals[kUnknown];
                r["status"] = std::string(kUnknown);
            }
            roles.push(r);
        }
        e["roles"] = roles;
        list.push(e);
    }
    Json t = Json::object();
    for (const auto& total : totals) t[total.first] = total.second;
    Json out = Json::object();
    out["briefs"] = list;
    out["totals"] = t;
    return out;
}

int requestsOf(const std::vector<RunReplies>& runs) {  // each run has its own requests
    int n = 0;
    for (const auto& run : runs) {
        std::vector<ReplyFacts> facts;
        for (const auto& r : run.rows) facts.push_back(r.facts);
        n += countLineages(facts);
    }
    return n;
}

std::string counted(std::int64_t n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); }

std::string sentence(const Json& d) {
    const std::string status = d["status"].asString(), cause = d["cause"].asString(), material = d["material"].asString();
    std::string s = status == "delivered"             ? "the whole answer came"
                    : status == "delivered_partial"   ? "only part of the answer came"
                    : status == "no_answer"           ? "no answer came"
                    : status == "no_viable_candidate" ? "the answer held no candidate"
                                                      : "the record does not say how much came";
    if (cause == "output_limit") s += "; it was cut off at the output limit";
    else if (cause == "context_exhausted") s += "; it was cut off because the context window was full";
    else if (cause == "reasoning_exhausted") s += "; the model used its room for reasoning";
    else if (cause == "invalid_music") s += ", but the program could not use it";
    else if (cause == "refusal") s += "; the model declined";
    else if (cause == "provider_error") s += "; an error came instead";
    if (material == "plan") s += " while it wrote the plan";
    else if (material == "role_tool_call") s += " while it called a tool";
    if (status == "delivered_partial") {
        const Json& n = d["recovered_notes"];
        s += n.isInt() ? "; " + counted(n.asInt(), "note", "notes") + " can be recovered" : std::string("; the record does not say how many notes came");
    }
    if (!d["output_tokens"].isInt()) return s + "; tokens not reported";
    s += "; " + counted(d["output_tokens"].asInt(), "output token", "output tokens");
    if (d["reasoning_tokens"].isInt()) s += ", " + std::to_string(d["reasoning_tokens"].asInt()) + " of them reasoning";
    return s;
}

}  // namespace

void addReplyFacts(Json& line, const std::string& text, const std::vector<ai::ToolCall>* calls, bool reasoningReported, int toolsOffered) {
    const Json& before = line;
    if (before["failed_before_sending"].asBool(false)) return;
    const std::int64_t toolCalls = before["tool_calls"].asInt(0);
    line["visible_chars"] = visibleLetters(text);
    line["tools_offered"] = toolsOffered;
    line["reasoning_reported"] = reasoningReported;
    if (const auto notes = wholeNotes(text, calls, toolCalls)) line["notes_parsed"] = *notes;
    if (const auto answer = Json::parse(text); answer.ok() && answer.value().isObject()) {
        const Json& a = answer.value();
        if (a["candidates"].isArray()) line["candidates"] = static_cast<std::int64_t>(a["candidates"].asArray().size());
    }
    line["diagnosis"] = diagnoseLine(line);
}

void addReplyFacts(Json& line, const ai::StructuredResponse& r, int toolsOffered) {
    // an answer cut by the context window, or refused by a check, was cleared and is kept aside: only its length and notes are read
    addReplyFacts(line, !r.text.empty() || r.refusedRaw ? r.text : r.refusedText, &r.toolCalls, r.usage.reasoningReported, toolsOffered);
}

Json diagnoseLine(const Json& line, bool musicRefused) {
    Json out = diagnosisOf(judge(line, musicRefused));
    if (uncertainEnd(line)) {
        out["status"] = out["recoverable_notes"] = out["recovered_notes"] = std::string(kUnknown);
        out["cause"] = std::string(kUncertain);
    }
    return out;
}

RunReplies repliesOfLog(const std::string& log, const Json& result, const std::string& run) {
    RunReplies out;
    out.run = plainName(run);
    out.mock = result["mock"].asBool(false);
    std::vector<Json> answers;
    std::vector<OpenRequest> dispatched;  // each id once
    std::set<std::string> asked, resulted;
    for (std::size_t at = 0; at < log.size();) {
        std::size_t end = log.find('\n', at);
        if (end == std::string::npos) end = log.size();
        const std::string line = text::trim(std::string_view(log).substr(at, end - at));
        at = end + 1;
        if (line.empty()) continue;
        const auto parsed = Json::parse(line);
        if (!parsed.ok() || !parsed.value().isObject()) {
            ++out.unreadableLines;
            continue;
        }
        const Json& l = parsed.value();
        const std::string event = l["event"].asString(), id = l["id"].asString();
        if (event == "dispatch") {
            if (asked.insert(id).second) dispatched.push_back({0, 0, id, plainName(l["role"].asString()), ""});
        }
        else if (event == "refused") ++out.neverSent;
        else if (event == "result" && (id.empty() || resulted.insert(id).second)) {
            if (l["failed_before_sending"].asBool(false)) ++out.neverSent;
            else if (uncertainEnd(l)) out.withoutEnd.push_back({0, 0, plainName(id), plainName(l["role"].asString()), plainName(l["failure_code"].asString())});
            else answers.push_back(l);
        }
    }
    for (auto& d : dispatched) {
        if (resulted.count(d.id)) continue;
        d.id = plainName(d.id);
        out.withoutEnd.push_back(std::move(d));
    }

    // What only the end of the run knows: the plan was refused, or a role's whole answer was not usable.
    std::set<std::string> refused;
    const Json& plan = result["plan"];
    out.planFailed = plan["real_path"].isString() && plan["real_path"].asString() != "ok";
    if (plan["refused_mgl_hash"].isString() || plan["status"].asString() == "refused" || plan["status"].asString() == "needs_repair") refused.insert("plan");
    if (result["generation"]["role_outcomes"].isArray())
        for (const auto& o : result["generation"]["role_outcomes"].asArray())
            if (o["fallback_reason_code"].asString() == kFallbackInvalidAnswer) refused.insert(o["role"].asString());
    std::vector<bool> music(answers.size(), false);
    for (std::size_t i = answers.size(); i-- > 0;) {
        const Json& l = answers[i];
        if (l["ok"].asBool(false) && !cutOffStop(stopName(l["stop_reason"].asString())) && refused.erase(l["role"].asString()) > 0) music[i] = true;
    }
    for (std::size_t i = 0; i < answers.size(); ++i) {
        const Json& l = answers[i];
        const std::string id = l["id"].asString(), key = l["request_key"].asString();
        out.rows.push_back(rowOf(l, music[i], id, key.empty() ? id : key));
    }
    return out;
}

Result<RunReplies> readRunReplies(const fs::path& runDir) {
    using R = Result<RunReplies>;
    std::error_code ec;
    const fs::path dir = fs::weakly_canonical(fs::absolute(runDir, ec), ec);
    const std::string name = plainName(pathToUtf8(dir.filename().empty() ? dir.parent_path().filename() : dir.filename()));
    if (const auto pin = loadJson(dir / "run.json"); pin && pin->isObject() && (*pin)["schema"].asString() == fac::kRunSchema) {
        auto r = factoryReplies(dir, *pin);
        if (!r.ok()) return r.error();
        RunReplies out = std::move(r).take();
        out.run = name;
        return R(std::move(out));
    }
    if (!fs::exists(dir / "wire.jsonl", ec))
        return R::fail("replies.folder", "'" + pathToUtf8(runDir) + "' is no run folder: it has neither a factory run.json nor a wire.jsonl");
    auto log = platform::readLimited(dir / "wire.jsonl", kMaxFile);
    if (!log.ok()) return log.error();
    return R(repliesOfLog(log.value(), loadJson(dir / "result.json").value_or(Json()), name));
}

Json repliesJson(const std::vector<RunReplies>& runs) {
    Json replies = Json::array(), open = Json::array();
    std::int64_t neverSent = 0, unreadable = 0;
    bool mock = false;
    for (const auto& run : runs) {
        neverSent += run.neverSent;
        for (const auto& o : run.withoutEnd) {
            Json e = Json::object();
            e["run"] = run.run;
            e["song"] = o.song;
            e["attempt"] = o.attempt;
            e["id"] = o.id;
            e["role"] = o.role;
            e["code"] = o.code;
            open.push(e);
        }
        unreadable += run.unreadableLines;
        mock = mock || run.mock;
        for (const auto& r : run.rows) {
            Json e = r.diagnosis;
            e["run"] = run.run;
            e["song"] = r.song;
            e["attempt"] = r.attempt;
            e["id"] = r.id;
            replies.push(e);
        }
    }
    Json out = batchOf(runs);
    out["schema"] = std::string(kReplyDiagnosisSchema);
    out["mock"] = mock;
    out["replies"] = replies;
    out["requests"] = requestsOf(runs);
    out["never_sent"] = neverSent;
    out["without_known_end"] = static_cast<std::int64_t>(open.asArray().size());
    out["without_known_end_requests"] = open;
    out["unreadable_lines"] = unreadable;
    return out;
}

std::string repliesText(const std::vector<RunReplies>& runs) {
    const Json j = repliesJson(runs);
    std::string t;
    const auto songText = [](const RunReplies& run, int number, int attempt) {
        std::string s = " song " + std::to_string(number);
        for (const auto& song : run.songs)
            if (song.first == number && !song.second.empty()) s += " \"" + song.second + "\"";
        return attempt > 1 ? s + " (try " + std::to_string(attempt) + ")" : s;
    };
    for (const auto& run : runs) {
        if (run.mock) t += run.run + " is a mock run: no model answered.\n";
        for (const auto& r : run.rows) {
            t += run.run;
            if (run.factory) {
                t += songText(run, r.song, r.attempt);
            } else if (!r.facts.role.empty()) {
                t += " " + r.facts.role;
            }
            t += ": " + sentence(r.diagnosis) + "\n";
        }
    }
    const Json& n = j["totals"];
    if (j["replies"].asArray().empty()) t += "These records hold no reply.\n";
    else {
        std::map<std::string, std::int64_t> by;  // every reply, also those of a run without a usable plan
        for (const auto& r : j["replies"].asArray()) ++by[r["status"].asString()];
        t += "Replies: " + std::to_string(j["replies"].asArray().size()) + "; " + std::to_string(by["delivered"]) + " whole, " +
             std::to_string(by["delivered_partial"]) + " in part, " + std::to_string(by["no_answer"]) + " without an answer, " +
             std::to_string(by["no_viable_candidate"]) + " without a candidate, " + std::to_string(by[kUnknown]) + " not known\n";
    }
    t += "Requests: " + std::to_string(j["requests"].asInt()) + " answered (a repeated one counts once), " + std::to_string(j["never_sent"].asInt()) +
         " never sent, " + std::to_string(j["without_known_end"].asInt()) + " without a known end\n";
    if (j["without_known_end"].asInt() > 0) t += "Without a known end: nobody knows whether the request arrived; it may have been charged.\n";
    for (const auto& run : runs)  // which ones, so that the person can look them up
        for (const auto& o : run.withoutEnd)
            t += "- " + run.run +
                 (run.factory ? o.song > 0 ? songText(run, o.song, o.attempt) : std::string(", a song that the log does not name")
                              : (o.role.empty() ? "" : " " + o.role) + ", request " + (o.id.empty() ? std::string("without a name") : o.id)) +
                 (o.code.empty() ? ": no end is recorded\n" : ": " + o.code + "\n");
    if (n["no_candidate"].asInt() > 0) t += "Runs without a plan that could be used: " + std::to_string(n["no_candidate"].asInt()) + "\n";
    if (n["not_sent"].asInt() > 0) t += "Not sent yet: " + counted(n["not_sent"].asInt(), "song", "songs") + "\n";
    if (j["unreadable_lines"].asInt() > 0) t += counted(j["unreadable_lines"].asInt(), "line of the log", "lines of the log") + " could not be read\n";
    return t;
}

}  // namespace mg::orch
