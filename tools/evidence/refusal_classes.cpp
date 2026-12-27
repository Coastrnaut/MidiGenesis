// MG-1352 (CAP-0066, with MG-1370's stop-reason records): `mg_evidence refusal-classes`
// (specs/1352-mg-1352-privacy-provider-experiment-runner-mg-evidence-system-measur/contracts/refusal-classes.md).
// Reads one wire log per song and puts every request in one class: a content refusal only when the provider's stop
// reason says so (`refusal`, or `content_filter` on the OpenAI-compatible local route), never from an HTTP status or a
// failure kind; truncated, malformed and over-long answers are output problems; every other sent failure is a provider
// failure. Each song gets one outcome, and a dispatch after a content refusal fails the run (the client must have
// stopped). Read-only: nothing written, no network, no provider; answer text, prompts, request ids, failure messages,
// key labels and paths are never read into the report.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"
#include "refusals.h"

#include "midigenesis/core/json.h"

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kSchema = "mg.evidence.refusal_classes/1";
constexpr std::size_t kNoteValueBytes = 32;

// The class names in report order (data-model.md).
const std::array<const char*, 6> kClasses = {"content_refusal", "output_problem", "provider_failure",
                                             "not_sent",        "uncertain",      "answered"};
// The song outcomes in priority order (research R4).
const std::array<const char*, 5> kOutcomes = {"stopped_by_refusal", "repair_route", "provider_failure", "uncertain",
                                              "completed"};

// Stop reasons the providers report (research R3): Claude's, then the OpenAI-compatible route's.
bool knownStopReason(const std::string& s) {
    static const std::set<std::string> known = {"end_turn", "max_tokens",   "stop_sequence", "tool_use",
                                                "pause_turn", "refusal",    "model_context_window_exceeded",
                                                "stop",       "length",     "tool_calls",    "function_call",
                                                "content_filter"};
    return known.count(s) > 0;
}

bool refusalStop(const std::string& s) { return s == "refusal" || s == "content_filter"; }
bool limitStop(const std::string& s) { return s == "max_tokens" || s == "length" || s == "model_context_window_exceeded"; }

std::string baseName(const std::string& path) {
    const std::string name = pathToUtf8(pathFromUtf8(path).filename());
    return name.empty() ? std::string("(unnamed)") : name;
}

struct Song {
    std::string file;  // base name only
    std::vector<mg::Json> lines;
};

// One file: LF lines, each a JSON object, with a final line break (an empty file has no lines).
Song readSong(const std::string& path) {
    Song s;
    s.file = baseName(path);
    const auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the wire log " + s.file);
    const std::string& t = *bytes;
    if (!t.empty() && t.back() != '\n')
        throw EvidenceError(kExitRefused, "evidence.refusal.damaged", s.file + ": the last line has no line break");
    std::size_t start = 0, lineNo = 0;
    while (start < t.size()) {
        const std::size_t end = t.find('\n', start);
        ++lineNo;
        const std::string_view line(t.data() + start, end - start);
        const auto j = parseJson(line);
        if (!j || !j->isObject())
            throw EvidenceError(kExitRefused, "evidence.refusal.damaged",
                                s.file + ": line " + std::to_string(lineNo) + " is not a JSON object");
        s.lines.push_back(*j);
        start = end + 1;
    }
    return s;
}

struct Tally {
    std::map<std::string, std::int64_t> classes, failureKinds, outcomes;
    std::set<std::string> notes;
    std::int64_t refusedSongs = 0, songsWithoutAnswer = 0;
    mg::JsonArray perSong;
};

// The class of one closed request (a `result` line), research R2/R3 in order.
std::string classOf(const mg::Json& r, std::set<std::string>& notes) {
    const bool ok = r["ok"].asBool();
    const std::string stop = r["stop_reason"].asString();
    const std::string code = r["failure_code"].asString();
    const std::string kind = r["failure_kind"].asString();
    if (r["failed_before_sending"].asBool()) return "not_sent";
    if (refusalStop(stop)) return "content_refusal";
    if (code == "response.truncated") return "output_problem";  // arrives with kind limit_exceeded: the code goes first
    if (kind == "malformed_response" || kind == "context_exhausted") return "output_problem";
    if (kind == "refusal") {  // a refusal kind without a refusal stop reason is inconsistent: not counted as a refusal
        notes.insert("refusal_kind_without_stop_reason");
        return "output_problem";
    }
    if (ok && limitStop(stop)) return "output_problem";
    if (ok && stop.empty()) {
        notes.insert("empty_stop_reason");
        return "output_problem";
    }
    if (!stop.empty() && !knownStopReason(stop)) {
        notes.insert("unknown_stop_reason:" + stop.substr(0, kNoteValueBytes));
        return "output_problem";
    }
    if (!ok) return "provider_failure";
    return "answered";
}

void classifySong(const Song& s, Tally& t) {
    std::map<std::string, std::int64_t> mine;
    bool open = false, refused = false;
    std::int64_t position = 0;  // 1-based request position in the file
    auto count = [&](const std::string& cls) { ++mine[cls]; };
    for (const auto& line : s.lines) {
        const std::string event = line["event"].asString();
        if (event == "dispatch") {
            if (open) count("uncertain");
            ++position;
            if (refused)
                throw EvidenceError(kExitValidation, "evidence.refusal.sent_after_refusal",
                                    s.file + ": request " + std::to_string(position) +
                                        " was sent after a content refusal (the client did not stop)");
            open = true;
        } else if (event == "result") {
            if (!open) ++position;  // a result without its dispatch line is still one request
            open = false;
            const std::string cls = classOf(line, t.notes);
            if (cls == "provider_failure") ++t.failureKinds[line["failure_kind"].asString().empty() ? std::string("unknown")
                                                                                                  : line["failure_kind"].asString()];
            if (cls == "content_refusal") refused = true;
            count(cls);
        } else if (event == "refused") {
            ++position;
            count("not_sent");
        } else if (event == "replay_refused" || event == "uncertain_not_resent") {
            t.notes.insert(event);
        }
        // backend, key_ring, usage_stop and other events are not requests (research R1).
    }
    if (open) count("uncertain");
    for (const auto& [cls, n] : mine) t.classes[cls] += n;
    std::string outcome = "completed";
    if (mine.count("content_refusal")) outcome = "stopped_by_refusal";
    else if (mine.count("output_problem")) outcome = "repair_route";
    else if (mine.count("provider_failure")) outcome = "provider_failure";
    else if (mine.count("uncertain")) outcome = "uncertain";
    ++t.outcomes[outcome];
    if (outcome == "stopped_by_refusal") ++t.refusedSongs;
    if (!mine.count("answered")) ++t.songsWithoutAnswer;
    mg::Json row = mg::Json::object();
    row["file"] = s.file;
    row["outcome"] = outcome;
    t.perSong.push_back(row);
}

Outcome runRefusalClasses(const Args& a) {
    const auto it = a.lists.find("wire");
    if (it == a.lists.end() || it->second.empty())
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "name at least one wire log: --wire FILE");
    std::string mock = "unknown";
    if (const auto m = a.value("mock")) {
        if (*m == "yes") mock = "mock";
        else if (*m == "no") mock = "real";
        else throw EvidenceError(kExitUsage, "evidence.usage.argument", "--mock takes yes or no");
    }
    const std::vector<std::string>& paths = it->second;
    const fs::path root = fs::absolute(pathFromUtf8(".")).lexically_normal();
    for (std::size_t i = 0; i < paths.size(); ++i)  // every path is checked before any file is opened
        if (auto r = refusedPath(fs::absolute(pathFromUtf8(paths[i])).lexically_normal(), root,
                                 "--wire " + std::to_string(i + 1)))
            throw EvidenceError(kExitRefused, r->code, r->message);
    std::vector<Song> songs;
    for (const auto& p : paths) songs.push_back(readSong(p));
    for (const auto& s : songs)  // the old route: logs written before MG-1080 are not classified (research R5)
        for (std::size_t i = 0; i < s.lines.size(); ++i)
            if (s.lines[i]["event"].asString() == "result" && !s.lines[i].contains("stop_reason"))
                throw EvidenceError(kExitRefused, "evidence.refusal.no_stop_reason",
                                    s.file + ": line " + std::to_string(i + 1) + " is a result without stop_reason");
    Tally t;
    for (const auto& s : songs) classifySong(s, t);

    mg::Json r = mg::Json::object();
    const auto songCount = static_cast<std::int64_t>(songs.size());
    r["songs"] = songCount;
    r["songs_without_answer"] = t.songsWithoutAnswer;
    mg::Json rate = mg::Json::object();
    rate["refused"] = t.refusedSongs;
    rate["songs"] = songCount;
    r["refusal_rate"] = rate;
    mg::Json classes = mg::Json::object();
    for (const char* c : kClasses) classes[c] = t.classes.count(c) ? t.classes.at(c) : std::int64_t{0};
    r["classes"] = classes;
    mg::Json kinds = mg::Json::object();
    for (const auto& [k, n] : t.failureKinds) kinds[k] = n;
    r["provider_failure_kinds"] = kinds;
    mg::Json outcomes = mg::Json::object();
    for (const char* o : kOutcomes) outcomes[o] = t.outcomes.count(o) ? t.outcomes.at(o) : std::int64_t{0};
    r["outcomes"] = outcomes;
    r["per_song"] = mg::Json(std::move(t.perSong));
    mg::JsonArray notes;
    for (const auto& n : t.notes) notes.push_back(mg::Json(n));
    r["notes"] = mg::Json(std::move(notes));
    r["mock"] = mock;

    std::string text = "refusal-classes: songs=" + std::to_string(songCount) + " refused=" + std::to_string(t.refusedSongs) +
                       " rate=" + std::to_string(t.refusedSongs) + "/" + std::to_string(songCount) +
                       " without_answer=" + std::to_string(t.songsWithoutAnswer) + " mock=" + mock + "\n  classes";
    for (const char* c : kClasses) text += std::string(" ") + c + "=" + std::to_string(classes[c].asInt());
    text += "\n  outcomes";
    for (const char* o : kOutcomes) text += std::string(" ") + o + "=" + std::to_string(outcomes[o].asInt());
    text += "\n";
    Outcome o = Outcome::ok(r);
    o.text = text;
    return o;
}

}  // namespace

Command refusalClassesCommand() {
    Command c;
    c.name = "refusal-classes";
    c.summary = "classify every request of one wire log per song: content refusal only by the stop reason (MG-1352)";
    c.schema = kSchema;
    c.usage = "--wire FILE [--wire FILE ...] [--mock yes|no] [--json]";
    c.valueOptions = {"mock"};
    c.listOptions = {"wire"};
    c.run = runRefusalClasses;
    return c;
}

}  // namespace mgevidence
