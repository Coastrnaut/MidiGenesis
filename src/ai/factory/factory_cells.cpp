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

Result<SongText> songText(const fs::path& dir, const Json& r) {
    using R = Result<SongText>;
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
    if (joined.isObject())
        for (const auto& seam : joined["seams"].asArray()) {
            const std::string note = seam["note"].asString();
            if (seam["kind"].asString() == "line_end") {  // a line that is lost here shows in no count
                std::string quoted = note.substr(std::min(note.find(": "), note.size()));
                quoted.erase(0, 2);
                if (!quoted.empty() && quoted.back() == '\r') quoted.pop_back();
                const auto raw = platform::readLimited(dir / "reply.txt", std::size_t{16} << 20);
                const int line = lineEndSeam(s.text, quoted, raw.ok() && sha256Hex(raw.value()) == s.lastReplySha256 ? raw.value() : std::string());
                s.warnings.push_back("joined at a line end after " + (line > 0 ? "line " + std::to_string(line) : "the line \"" + quoted + "\"") +
                                     " of joined.txt, not yet accepted by a person");
            }
            if (seam["kind"].asString() != "cut_line") continue;
            const auto colon = note.find(": ");  // the note ends with the text around the seam
            const auto at = colon == std::string::npos ? std::string::npos : s.text.find(note.substr(colon + 2));
            const std::string where = at == std::string::npos ? "" : " " + std::to_string(1 + std::count(s.text.begin(), s.text.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            s.warnings.push_back("joined inside line" + where + " of joined.txt, not yet accepted by a person");
        }
    return s;
}

std::string benchState(const std::string& recordState, const std::string& cls) {
    if (recordState == "replied" || recordState == "delivered") return "done";
    if (recordState == "held") return cls == "refused_by_model" ? "refused" : cls == "truncated" || cls == "continued" ? "stopped" : "done";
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
        out.push_back(line);
    }
    return out;
}

Result<Json> checkBenchCellsJsonl(std::string_view text) {
    using R = Result<Json>;
    if (text.empty()) return R::fail("factory.cell_cut_line", "line 1: the file is empty (no complete line)");
    std::map<std::string, std::int64_t> states{{"done", 0}, {"stopped", 0}, {"refused", 0}, {"not_run", 0}};
    std::int64_t lines = 0, old = 0;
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
        const bool isOld = line["old"].isBool() && line["old"].asBool();
        if (isOld || !b.contains("schema")) {  // an old line: read and counted, never filled in
            ++old;
            if (b["state"].isString() && states.count(b["state"].asString())) ++states[b["state"].asString()];
            continue;
        }
        if (b["state"].asString() == "not_run" && b["schema"].asString() == kBenchCellSchema) {  // a planned cell, no attempt
            ++states["not_run"];
            continue;
        }
        if (const std::string p = benchProblem(b); !p.empty()) return R::fail("factory.cell_incomplete", where + ": " + p);
        ++states[b["state"].asString()];
    }
    JsonObject st;
    for (const auto& [k, v] : states) st[k] = Json(v);
    return Json(JsonObject{{"lines", Json(lines)}, {"old", Json(old)}, {"states", Json(st)}});
}

}  // namespace mg::ai::factory
