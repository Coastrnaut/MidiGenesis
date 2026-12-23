// MG-3526: the bench part of a factory attempt record and the cells reader (see midigenesis/ai/factory.h and
// specs/3526-mg-3526-cell-charge-settings). Qt-free; reads records only, never request, reply or system text.
#include <algorithm>
#include <map>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::string cellFolderName(int n) {
    std::string s = std::to_string(n);
    return std::string(s.size() < 3 ? 3 - s.size() : 0, '0') + s;
}
fs::path attemptDir(const fs::path& run, int n, int k) { return run / "cells" / cellFolderName(n) / ("attempt-" + std::to_string(k)); }
int lastAttempt(const fs::path& run, int n) {
    int k = 0;
    while (fs::exists(attemptDir(run, n, k + 1))) ++k;
    return k;
}
Result<Json> loadJsonFile(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return Result<Json>(t.error());
    return Json::parse(t.value());
}

// The field rules of mg.bench_cell/1: "" when the bench part is complete, else the first missing or mistyped field.
std::string benchProblem(const Json& b) {
    if (!b.isObject()) return "bench";
    if (b["schema"].asString() != kBenchCellSchema) return "schema";
    static const std::map<std::string, int> kStates{{"done", 0}, {"stopped", 1}, {"refused", 2}, {"not_run", 3}};
    if (!b["state"].isString() || !kStates.count(b["state"].asString())) return "state";
    const Json& c = b["charge"];
    if (!c.isObject()) return "charge";
    if (!c.contains("billed_usd") || !(c["billed_usd"].isNull() || c["billed_usd"].isNumber())) return "charge.billed_usd";
    if (!c["source"].isString() || c["source"].asString().empty()) return "charge.source";
    if (!b.contains("estimate_usd") || !(b["estimate_usd"].isNull() || b["estimate_usd"].isNumber())) return "estimate_usd";
    const Json& s = b["settings"];
    if (!s.isObject()) return "settings";
    for (const char* k : {"route", "model", "effort", "cli_version", "sheet", "sheet_sha256", "binary_sha256"})
        if (!s[k].isString()) return std::string("settings.") + k;
    for (const char* k : {"max_tokens", "wall_limit_s"})
        if (!s[k].isInt()) return std::string("settings.") + k;
    if (!b["reached_model"].isBool()) return "reached_model";
    return "";
}

// The line of the joined text after which the texts were joined, from 1; 0 when it is not certain. `quoted` is the start of that line
// (at most 60 bytes, from the seam's note). The raw last reply ends the joined text when it came after this seam; else only a line
// that stands in the text once is certain.
int lineEndSeam(const std::string& text, const std::string& quoted, std::string lastReply) {
    lastReply.erase(0, std::min(lastReply.find_first_not_of("\r\n"), lastReply.size()));
    const std::size_t split = !lastReply.empty() && text.size() > lastReply.size() && text.compare(text.size() - lastReply.size(), std::string::npos, lastReply) == 0
                                  ? text.size() - lastReply.size() : 0;
    int found = 0, times = 0, number = 0;
    for (std::size_t start = 0; start < text.size();) {
        std::size_t end = std::min(text.find('\n', start), text.size());
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        ++number;
        if (line.substr(0, 60) == quoted) {
            if (end + 1 == split && !quoted.empty()) return number;
            found = number;
            ++times;
        }
        start = end + 1;
    }
    return times == 1 && !quoted.empty() ? found : 0;
}

}  // namespace

bool severalReplies(const Json& r) {
    return r["joined"].isObject() || r["continuation"].isObject() || r["turns"].asInt() > 1;
}

namespace {
constexpr const char* kAcceptanceSchema = "mg.factory.join_acceptance/1";

struct Offered {
    fs::path dir;
    JoinOffer offer;
};
Result<Offered> offered(const fs::path& run, int cell) {
    using R = Result<Offered>;
    const auto no = [&](const std::string& why) { return R::fail("factory.accept_join", "cell " + std::to_string(cell) + ": " + why); };
    const int k = lastAttempt(run, cell);
    if (k == 0) return no("it has no attempt");
    Offered o;
    o.dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(o.dir / "record.json");
    if (!rec.ok()) return R(rec.error());
    const Json& r = rec.value();
    bool open = false;  // the runner joined it inside a line (older records) or at a line end; a person can still accept it
    for (const auto& s : r["joined"]["seams"].isArray() ? r["joined"]["seams"].asArray() : JsonArray{}) open = open || s["kind"].asString() == "cut_line" || s["kind"].asString() == "line_end";
    if (r["class"].asString() != "ok" || !r["joined"].isObject() || (r["joined"]["resolved"].asBool(false) && !open))
        return no("its last attempt has no join that waits for a person");
    auto stream = platform::readLimited(o.dir / "stream.jsonl", std::size_t{64} << 20);
    if (!stream.ok()) return no("stream.jsonl cannot be read: " + stream.error().message);
    const StreamFacts facts = streamFacts(stream.value());
    const Json& known = r["continuation"]["replies"];
    if (known.isArray())  // the stream must still hold the replies that the record names
        for (std::size_t i = 0; i < known.asArray().size(); ++i) {
            const std::string want = known.asArray()[i]["text_sha256"].asString();
            if (!want.empty() && (i >= facts.replies.size() || sha256Hex(facts.replies[i].text) != want))
                return no("stream.jsonl does not hold reply " + std::to_string(i + 1) + " of the record");
        }
    const Join j = joinExactly(facts.replies);
    if (!j.joined) return no("stream.jsonl holds fewer than two texts");
    if (r["joined"]["resolved"].asBool(false) && sha256Hex(j.text) != r["joined"]["sha256"].asString())
        return no("the replies put together exactly are not the text that the runner joined");
    o.offer = JoinOffer{j.text, sha256Hex(j.text), j.seams};
    return o;
}
}  // namespace

Result<JoinOffer> offerJoin(const fs::path& run, int cell) {
    auto o = offered(run, cell);
    if (!o.ok()) return Result<JoinOffer>(o.error());
    return o.value().offer;
}

Status acceptJoin(const fs::path& run, int cell, const std::string& joinedSha256, const std::string& author, std::int64_t now) {
    if (author.empty() || author.size() > 120) return Status::fail("factory.accept_join", "--author NAME (1..120 characters) is required");
    auto o = offered(run, cell);
    if (!o.ok()) return Status(o.error());
    const JoinOffer& offer = o.value().offer;
    const fs::path& dir = o.value().dir;
    if (offer.sha256 != joinedSha256) return Status::fail("factory.accept_join", "--joined-sha256 is not the sha256 of the text that was shown; nothing was written");
    if (fs::exists(dir / "acceptance.json")) return Status::fail("factory.accept_join", "the join is already accepted");
    if (auto s = platform::saveAtomic(dir / "joined.txt", offer.text); !s.ok()) return s;
    JsonArray seams;
    for (const auto& s : offer.seams) seams.push_back(Json(JsonObject{{"kind", Json(s.kind)}, {"note", Json(s.note)}, {"line", Json(s.line)}}));
    return platform::saveAtomic(dir / "acceptance.json", Json(JsonObject{{"schema", Json(kAcceptanceSchema)}, {"cell", Json(cell)}, {"author", Json(author)},
                                                                    {"accepted_at", Json(now)}, {"joined_sha256", Json(offer.sha256)},
                                                                    {"seams", Json(seams)}}).dump() + "\n");
}

Status acceptRetry(const fs::path& run, int cell, const std::string& replySha256, const std::string& author, std::int64_t now) {
    const auto no = [](const std::string& why) { return Status::fail("factory.accept_retry", why + "; nothing was written"); };
    if (author.empty() || author.size() > 120) return no("--author NAME (1..120 characters) is required");
    const int k = lastAttempt(run, cell);
    if (k == 0) return no("cell " + std::to_string(cell) + " has no attempt");
    const fs::path dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(dir / "record.json");
    if (!rec.ok() || rec.value()["class"].asString() != "safety_retried")
        return no("the last attempt of cell " + std::to_string(cell) + " is no answer from Claude Code's own second try");
    auto text = platform::readLimited(dir / "reply.txt", std::size_t{16} << 20);
    if (!text.ok() || sha256Hex(text.value()) != rec.value()["reply_sha256"].asString()) return no("reply.txt is missing or changed");
    if (sha256Hex(text.value()) != replySha256) return no("--reply-sha256 is not the sha256 of reply.txt");
    if (rec.value()["safety_stop"]["also_continued"].asBool(false))
        return no("the answer was also continued past the output limit, so reply.txt is only its last part; read stream.jsonl by hand");
    if (fs::exists(dir / "acceptance.json")) return no("the answer is already accepted");
    return platform::saveAtomic(dir / "acceptance.json", Json(JsonObject{{"schema", Json(kRetryAcceptanceSchema)}, {"cell", Json(cell)},
                                                                    {"author", Json(author)}, {"accepted_at", Json(now)},
                                                                    {"reply_sha256", Json(replySha256)}}).dump() + "\n");
}

std::string safetyStopOf(const fs::path& run, int cell) {
    const int k = lastAttempt(run, cell);
    if (k == 0) return "";
    const fs::path dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(dir / "record.json");
    if (!rec.ok()) return "";
    const std::string code = rec.value()["code"].asString();
    if (rec.value()["safety_stop"].isObject()) return code.empty() ? "answered_after_safety_stop" : code;  // our own block
    if (code == "cli.safety_stop" || code == "factory.safety_retried") return code;
    if (code != "cli.model_swap" && code != "cli.error_result" && code != "factory.cli_continued") return "";
    auto stream = platform::readLimited(dir / "stream.jsonl", std::size_t{64} << 20);
    if (!stream.ok()) return "";
    const StreamFacts f = streamFacts(stream.value());
    return (f.safetyStop || f.refusalEvent || f.refusalRetries > 0) && !f.otherModel ? code : std::string();
}

std::string safetyGroupOf(const fs::path& run, int cell, const std::string& route) {  // MG-4164
    const int k = lastAttempt(run, cell);
    if (k == 0) return "";
    const fs::path dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(dir / "record.json");
    if (!rec.ok() || !rec.value().isObject()) return "";
    const Json& r = rec.value();
    std::string state = r["state"].asString(), cls = r["class"].asString();
    if (state == "sending")  // MG-3675: as readRunCells reads a record that never ended
        if (auto v = loadJsonFile(dir / "recovery.json"); v.ok()) {
            state = v.value()["state"].asString("uncertain");
            cls = v.value()["class"].asString("uncertain");
        }
    bool answer = benchState(state, cls) == "done";
    if (cls == "safety_retried") {  // an answer only once a person accepted it (MG-4119 FR-016, as withAcceptedJoin reads it)
        auto a = loadJsonFile(dir / "acceptance.json");
        answer = a.ok() && a.value()["schema"].asString() == kRetryAcceptanceSchema &&
                 a.value()["reply_sha256"].asString() == r["reply_sha256"].asString() && !r["reply_sha256"].asString().empty();
    }
    if (!answer) return "";
    if (r["safety_stop"].isObject() || r["bench"]["safety_stop"].asBool(false)) return kGroupAnsweredAfterSafetyStop;
    if (route != "cli") return "";  // only Claude Code writes the stream that can show a stop
    auto stream = platform::readLimited(dir / "stream.jsonl", std::size_t{64} << 20);
    if (!stream.ok() || stream.value().find_first_not_of(" \t\r\n") == std::string::npos) return kGroupSafetyStopUnknown;
    const StreamFacts f = streamFacts(stream.value());
    return (f.safetyStop || f.refusalEvent || f.refusalRetries > 0) && !f.otherModel ? kGroupAnsweredAfterSafetyStop : "";
}

Json withAcceptedJoin(const fs::path& dir, Json r) {
    if (r["class"].asString() == "safety_retried") {  // MG-4119: an answer of Claude Code's own second try, accepted by a person
        auto a = loadJsonFile(dir / "acceptance.json");
        if (a.ok() && a.value()["schema"].asString() == kRetryAcceptanceSchema && a.value()["reply_sha256"].asString() == r["reply_sha256"].asString() &&
            r["state"].asString() == "held") {
            r["state"] = Json("replied");
            r["safety_stop"]["accepted_by"] = a.value()["author"];
        }
        return r;
    }
    auto a = loadJsonFile(dir / "acceptance.json");
    if (!a.ok() || a.value()["schema"].asString() != kAcceptanceSchema || !r["joined"].isObject() || r["class"].asString() != "ok") return r;
    r["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", a.value()["joined_sha256"]}, {"parent_sha256", r["reply_sha256"]},
                                  {"seams", a.value()["seams"]}, {"accepted_by", a.value()["author"]}});
    if (r["state"].asString() == "held") r["state"] = Json("replied");
    return r;
}

Result<SongText> songText(const fs::path& dir, const Json& record) {
    using R = Result<SongText>;
    const Json r = withAcceptedJoin(dir, record);
    SongText s;
    s.lastReplySha256 = r["reply_sha256"].asString();
    s.rule = r["continuation"]["rule"].asString();
    s.severalReplies = severalReplies(r);
    const Json& joined = r["joined"];
    s.file = joined.isObject() ? "joined.txt" : "reply.txt";
    if (joined.isObject() && !joined["resolved"].asBool(false))
        return R::fail("factory.joined_unresolved", "the replies of this song could not be joined (" + joined["note"].asString() + "); read them by hand");
    auto text = platform::readLimited(dir / s.file, std::size_t{16} << 20);
    if (!text.ok() && joined.isObject())
        return R::fail("factory.joined_missing", "the record says that the song is in joined.txt, but it cannot be read: " + text.error().message);
    if (!text.ok()) return R::fail("cli.io", "cannot read " + pathToUtf8(dir / s.file) + ": " + text.error().message);
    s.text = text.value();
    s.sha256 = sha256Hex(s.text);
    if (s.sha256 != (joined.isObject() ? joined["sha256"].asString() : s.lastReplySha256))
        return joined.isObject() ? R::fail("factory.joined_mismatch", "joined.txt does not hash to the sha256 in the attempt's record")
                                 : R::fail("factory.reply_mismatch", "reply.txt does not hash to the attempt's reply_sha256");
    if (joined.isObject()) {
        const std::string person = joined["accepted_by"].asString();
        const std::string who = " of joined.txt, " + (!person.empty() ? "accepted by " + person
                                                      : joined["bar_rule"].asBool(false) ? std::string("accepted by the BAR rule, not by a person")
                                                                                         : std::string("not yet accepted by a person"));
        for (const auto& seam : joined["seams"].asArray()) {
            const std::string note = seam["note"].asString();
            const auto known = seam["line"].asInt();  // the line on which the next text begins; not in older records
            if (seam["kind"].asString() == "accepted") s.warnings.push_back("joined at line " + std::to_string(known) + who);
            if (seam["kind"].asString() == "repeat") {
                std::string gone = seam["removed"].asString();
                for (std::size_t at = 0; (at = gone.find('\n', at)) != std::string::npos; at += 3) gone.replace(at, 1, " / ");
                if (gone.size() > 200) gone = gone.substr(0, 200) + "...";
                s.warnings.push_back(gone.empty() ? note + " by an older rule, a bar can be missing" + who  // older records do not hold the lines
                                                  : "repeated lines taken out before line " + std::to_string(known) + who + ": " + gone);
            }
            if (seam["kind"].asString() == "inside_line")  // MG-4182: decided by the two readings, not by a person
                s.warnings.push_back("joined inside line " + std::to_string(known) + " (" +
                                     (seam["reading"].asString() == "with_break" ? std::string("with a line break") : std::string("as sent")) +
                                     "): " + seam["reason"].asString() + who);
            if (seam["kind"].asString() == "line_end") {  // a line that is lost here shows in no count
                std::string quoted = note.substr(std::min(note.find(": "), note.size()));
                quoted.erase(0, 2);
                if (!quoted.empty() && quoted.back() == '\r') quoted.pop_back();
                const auto raw = platform::readLimited(dir / "reply.txt", std::size_t{16} << 20);
                const auto line = known > 1 ? known - 1
                                            : lineEndSeam(s.text, quoted, raw.ok() && sha256Hex(raw.value()) == s.lastReplySha256 ? raw.value() : std::string());
                s.warnings.push_back("joined at a line end after " + (line > 0 ? "line " + std::to_string(line) : "the line \"" + quoted + "\"") + who);
            }
            if (seam["kind"].asString() != "cut_line") continue;
            const auto colon = note.find(": ");  // the note ends with the text around the seam
            const auto at = colon == std::string::npos ? std::string::npos : s.text.find(note.substr(colon + 2));
            const std::string where = at == std::string::npos ? "" : " " + std::to_string(1 + std::count(s.text.begin(), s.text.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            s.warnings.push_back("joined inside line" + where + who);
        }
    }
    return s;
}

std::string benchState(const std::string& recordState, const std::string& cls) {
    if (recordState == "replied" || recordState == "delivered") return "done";
    if (recordState == "held")  // MG-4119: a safety stop is refused; a song of Claude Code's own second try waits for a person
        return cls == "refused_by_model" || cls == "safety_stop" ? "refused"
               : cls == "truncated" || cls == "continued" || cls == "safety_retried" || cls == "safety_retry_limit_reached" ? "stopped" : "done";
    if (recordState == "refused") return "refused";
    return "stopped";  // failed, sending, uncertain and anything unknown: started and not finished
}

Json benchPart(const Arm& arm, const std::string& routeName, const std::string& cliVersion, const std::string& binarySha256,
               const std::string& recordState, const std::string& cls, const Json& sendIdentity, bool reachedModel) {
    Json charge = Json::object();
    if (routeName == "mock") {
        charge["billed_usd"] = Json(0.0);
        charge["source"] = Json("mock: no charge");
    } else if (routeName == "cli") {
        charge["billed_usd"] = Json();
        charge["source"] = Json("subscription: not billed per call");
    } else {
        charge["billed_usd"] = Json();
        charge["source"] = Json("not reported by the route");
    }
    const Json& est = sendIdentity["cell"]["cost_estimate_usd"];  // the one call's estimate (MG-1205 cell record)
    Json settings = Json::object();
    settings["route"] = Json(arm.route);
    settings["model"] = Json(arm.model);
    settings["effort"] = Json(arm.effort);
    settings["max_tokens"] = Json(static_cast<std::int64_t>(arm.maxTokens));
    settings["wall_limit_s"] = Json(static_cast<std::int64_t>(arm.wallLimitS));
    settings["cli_version"] = Json(cliVersion);
    settings["sheet"] = Json(arm.sheet);
    settings["sheet_sha256"] = Json(arm.sheetSha256);
    settings["binary_sha256"] = Json(binarySha256);
    Json b = Json::object();
    b["schema"] = Json(kBenchCellSchema);
    b["state"] = Json(benchState(recordState, cls));
    b["charge"] = charge;
    b["estimate_usd"] = est.isNumber() ? est : Json();
    b["settings"] = settings;
    b["reached_model"] = Json(reachedModel);
    return b;
}

Result<std::vector<Json>> readRunCells(const fs::path& runDir) {
    using R = Result<std::vector<Json>>;
    auto pin = loadJsonFile(runDir / "run.json");
    if (!pin.ok()) return R::fail("factory.run", "not a factory run folder");
    std::vector<Json> out;
    const std::string route = pin.value()["arm"]["route"].asString();  // MG-4164: the run's arm, also for old lines
    for (const auto& c : pin.value()["cells"].asArray()) {
        const int n = static_cast<int>(c["number"].asInt());
        const int k = lastAttempt(runDir, n);
        Json line = Json::object();
        line["cell"] = Json(n);
        line["title"] = c["title"];
        line["attempt"] = Json(k);
        if (k == 0) {
            line["old"] = Json(false);
            line["bench"] = Json(JsonObject{{"schema", Json(kBenchCellSchema)}, {"state", Json("not_run")}});
            out.push_back(line);
            continue;
        }
        auto rec = loadJsonFile(attemptDir(runDir, n, k) / "record.json");
        if (!rec.ok() || !rec.value().isObject())
            return R::fail("factory.cell_unreadable", "cell " + std::to_string(n) + ": the attempt record cannot be read");
        const Json& r = rec.value();
        std::string state = r["state"].asString();
        std::string cls = r["class"].asString();
        if (state == "sending")  // MG-3675: a recovery is the outcome of a record that never ended
            if (auto v = loadJsonFile(attemptDir(runDir, n, k) / "recovery.json"); v.ok()) {
                state = v.value()["state"].asString("uncertain");
                cls = v.value()["class"].asString("uncertain");
            }
        if (r.contains("bench")) {
            Json b = r["bench"];
            if (const std::string p = benchProblem(b); !p.empty())
                return R::fail("factory.cell_incomplete", "cell " + std::to_string(n) + ": the bench part lacks a valid " + p);
            if (r["state"].asString() == "sending") b["state"] = Json(benchState(state, cls));
            line["old"] = Json(false);
            line["bench"] = b;
        } else {
            line["old"] = Json(true);
            line["bench"] = Json(JsonObject{{"state", Json(benchState(state, cls))}});
        }
        if (const std::string g = safetyGroupOf(runDir, n, route); !g.empty()) line["group"] = Json(g);  // MG-4164
        out.push_back(line);
    }
    return out;
}

Result<Json> checkBenchCellsJsonl(std::string_view text, bool withCells) {
    using R = Result<Json>;
    if (text.empty()) return R::fail("factory.cell_cut_line", "line 1: the file is empty (no complete line)");
    std::map<std::string, std::int64_t> states{{"done", 0}, {"stopped", 0}, {"refused", 0}, {"not_run", 0}};
    std::map<std::string, std::int64_t> plainStates = states;  // MG-4164: the lines in neither group
    std::int64_t lines = 0, old = 0, plainLines = 0, plainOld = 0;
    JsonArray answeredCells, unknownCells;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t nl = text.find('\n', pos);
        ++lines;
        const std::string where = "line " + std::to_string(lines);
        if (nl == std::string_view::npos) return R::fail("factory.cell_cut_line", where + ": the last line has no final newline (cut)");
        std::string_view raw = text.substr(pos, nl - pos);
        if (!raw.empty() && raw.back() == '\r') raw.remove_suffix(1);
        pos = nl + 1;
        auto j = Json::parse(raw);
        if (!j.ok() || !j.value().isObject()) return R::fail("factory.cell_cut_line", where + ": not a complete JSON object");
        const Json& line = j.value();
        if (!line["cell"].isInt()) return R::fail("factory.cell_incomplete", where + ": cell");
        const Json& b = line["bench"];
        std::string group;  // MG-4164
        if (line.contains("group")) {
            group = line["group"].isString() ? line["group"].asString() : std::string();
            if (group != kGroupAnsweredAfterSafetyStop && group != kGroupSafetyStopUnknown)
                return R::fail("factory.cell_incomplete", where + ": group (answered_after_safety_stop or safety_stop_unknown)");
            (group == kGroupAnsweredAfterSafetyStop ? answeredCells : unknownCells).push_back(line["cell"]);
        }
        const bool isOld = line["old"].isBool() && line["old"].asBool();
        std::string counted;  // the state this line counts under, "" when none
        if (isOld || !b.contains("schema")) {  // an old line: read and counted, never filled in
            ++old;
            if (group.empty()) ++plainOld;
            if (b["state"].isString() && states.count(b["state"].asString())) counted = b["state"].asString();
        } else if (b["state"].asString() == "not_run" && b["schema"].asString() == kBenchCellSchema) {  // a planned cell, no attempt
            counted = "not_run";
        } else {
            if (const std::string p = benchProblem(b); !p.empty()) return R::fail("factory.cell_incomplete", where + ": " + p);
            counted = b["state"].asString();
        }
        if (!counted.empty()) ++states[counted];
        if (group.empty()) {
            ++plainLines;
            if (!counted.empty()) ++plainStates[counted];
        }
    }
    JsonObject st;
    for (const auto& [k, v] : states) st[k] = Json(v);
    Json summary(JsonObject{{"lines", Json(lines)}, {"old", Json(old)}, {"states", Json(st)}});
    if (answeredCells.empty() && unknownCells.empty()) return summary;  // FR-006: today's bytes
    JsonObject plain;
    for (const auto& [k, v] : plainStates) plain[k] = Json(v);
    Json groups(JsonObject{{kGroupAnsweredAfterSafetyStop, Json(static_cast<std::int64_t>(answeredCells.size()))},
                           {kGroupSafetyStopUnknown, Json(static_cast<std::int64_t>(unknownCells.size()))}});
    if (withCells) {  // FR-013: the cell numbers of each group, in file order
        groups[std::string(kGroupAnsweredAfterSafetyStop) + "_cells"] = Json(std::move(answeredCells));
        groups[std::string(kGroupSafetyStopUnknown) + "_cells"] = Json(std::move(unknownCells));
    }
    summary["groups"] = groups;
    summary["without_groups"] = Json(JsonObject{{"lines", Json(plainLines)}, {"old", Json(plainOld)}, {"states", Json(plain)}});
    return summary;
}

}  // namespace mg::ai::factory
