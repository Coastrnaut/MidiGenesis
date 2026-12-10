// MG-913: the recorded-plan corpus loader and source census of scripts/experiments/corpus.py (see corpus.h), with the
// shared helpers of corpus_util.h. Reads only the listed sources; copies no reply, prompt, plan or message text.
#include "midigenesis/analysis/corpus.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>

#include "corpus_util.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/core/project.h"

namespace mg::analysis::corpus {

namespace detail {

fs::path pathOf(const std::string& utf8) { return pathFromUtf8(utf8); }
std::string utf8Of(const fs::path& p) { return pathToUtf8(p); }

fs::path absoluteOf(const std::string& utf8) {
    std::error_code ec;
    fs::path a = fs::absolute(pathOf(utf8.empty() ? std::string(".") : utf8), ec);
    return (ec ? pathOf(utf8) : a).lexically_normal();
}

void guardPath(const fs::path& p) {
    std::string t = utf8Of(p.lexically_normal());
    for (char& ch : t) {
        if (ch == '\\') ch = '/';
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    t = "/" + t + "/";
    // The two names are built from pieces so this file never spells either path.
    const std::string sealed = std::string("/out/") + "r6-" + "holdout/";
    const std::string backup = std::string("/midigenesis-") + "holdout-" + "backup/";
    if (t.find(sealed) != std::string::npos || t.find(backup) != std::string::npos)
        fail("corpus.holdout_path", "refused: the path names the sealed holdout or its backup; corpus commands never read them");
}

std::string readBytes(const fs::path& p) {
    guardPath(p);
    auto t = readText(utf8Of(p));
    if (!t.ok()) fail("corpus.io", "cannot read " + utf8Of(p.filename()) + ": " + t.error().message);
    return t.value();
}

std::string readTextLf(const fs::path& p) {
    std::string b = readBytes(p);
    std::string out;
    out.reserve(b.size());
    for (std::size_t i = 0; i < b.size(); ++i) {
        if (b[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < b.size() && b[i + 1] == '\n') ++i;
        } else {
            out.push_back(b[i]);
        }
    }
    return out;
}

Json readJson(const fs::path& p) {
    auto j = Json::parse(readTextLf(p));
    if (!j.ok()) fail("corpus.parse", utf8Of(p.filename()) + " is not JSON: " + j.error().message);
    return j.value();
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char ch = text[i];
        if (ch == '\n' || ch == '\r') {
            out.push_back(cur);
            cur.clear();
            if (ch == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::vector<Json> readJsonl(const fs::path& p) {
    std::vector<Json> out;
    for (const auto& line : splitLines(readTextLf(p))) {
        if (strip(line).empty()) continue;
        auto j = Json::parse(line);
        if (!j.ok()) fail("corpus.parse", utf8Of(p.filename()) + " holds a line that is not JSON: " + j.error().message);
        out.push_back(j.value());
    }
    return out;
}

std::string sha256Of(const fs::path& p) { return sha256Hex(readBytes(p)); }
std::string sha256LfOf(const fs::path& p) { return sha256HexLf(readBytes(p)); }  // MG-1026

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return v.size() > 0;
        case Json::Type::Object: return v.size() > 0;
    }
    return false;
}

bool pyEqual(const Json& a, const Json& b) {
    if (a.isNumber() && b.isNumber()) {
        if (a.isInt() && b.isInt()) return a.asInt() == b.asInt();
        return a.asDouble() == b.asDouble();
    }
    if (a.isBool() && b.isNumber()) return (a.asBool() ? 1.0 : 0.0) == b.asDouble();
    if (b.isBool() && a.isNumber()) return (b.asBool() ? 1.0 : 0.0) == a.asDouble();
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (!pyEqual(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.size() != b.size()) return false;
        for (const auto& [k, v] : a.asObject()) {
            if (!b.contains(k) || !pyEqual(v, b[k])) return false;
        }
        return true;
    }
    return a == b;
}

std::string pyStr(const Json& v) { return pyjson::str(v); }

std::string pyRepr(const Json& v) {
    if (!v.isString()) return pyjson::str(v);
    const std::string s = v.asString();
    const char q = (s.find('\'') != std::string::npos && s.find('"') == std::string::npos) ? '"' : '\'';
    std::string out(1, q);
    static const char* hex = "0123456789abcdef";
    for (unsigned char ch : s) {
        if (ch == '\\') out += "\\\\";
        else if (ch == static_cast<unsigned char>(q)) out += std::string("\\") + q;
        else if (ch == '\n') out += "\\n";
        else if (ch == '\r') out += "\\r";
        else if (ch == '\t') out += "\\t";
        else if (ch < 0x20 || ch == 0x7f) out += std::string("\\x") + hex[ch >> 4] + hex[ch & 15];
        else out.push_back(static_cast<char>(ch));
    }
    out.push_back(q);
    return out;
}

static bool isWs(char ch) { return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f'; }

std::string strip(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && isWs(s[a])) ++a;
    while (b > a && isWs(s[b - 1])) --b;
    return s.substr(a, b - a);
}

std::vector<std::string> splitWs(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (isWs(ch)) {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string relOf(const fs::path& root, const fs::path& p) {
    fs::path r = p.lexically_normal().lexically_relative(root);
    return utf8Of(r.generic_u8string().empty() ? fs::path(".") : fs::path(r.generic_u8string()));
}

static std::vector<std::string> partsOf(const fs::path& p) {
    std::vector<std::string> out;
    for (const auto& part : p) out.push_back(utf8Of(part));
    return out;
}

void sortPaths(std::vector<fs::path>& paths) {
    std::sort(paths.begin(), paths.end(), [](const fs::path& a, const fs::path& b) { return partsOf(a) < partsOf(b); });
}

Json tallyOf(const std::vector<std::string>& values) {
    std::map<std::string, std::int64_t> t;
    for (const auto& v : values) ++t[v];
    Json o = Json::object();
    for (const auto& [k, n] : t) o[k] = Json(n);
    return o;
}

}  // namespace detail

using namespace detail;

namespace {

constexpr const char* kSourcesSchema = "midigenesis.r6.corpus_sources.v1";
constexpr const char* kCensusSchema = "midigenesis.r6.corpus_census.v1";
constexpr const char* kHere = "scripts/experiments";
const std::vector<std::string> kKinds = {"mg286_run", "mg286_report", "run_meta", "wire_tree", "mg642_song", "client_session"};
const std::set<std::string> kLlmArms = {"claude-direct-mgl", "claude-tools", "local-llm", "local-llm-tools"};
const std::set<std::string> kCapStops = {"max_tokens", "length"};
constexpr double kRtC121Threshold = 0.20;

Json blank(const std::string& kind, const std::string& rid, const std::string& source, const std::string& file) {
    Json r = Json::object();
    r["id"] = rid;
    r["kind"] = kind;
    r["source"] = source;
    r["file"] = file;
    for (const char* k : {"provider", "model", "date", "label", "arm", "prompt", "seed", "status", "mgl_sha256", "midi_sha256", "plan_file",
                          "plan_sha256_ok", "requests", "repairs", "input_tokens", "output_tokens", "reasoning_tokens", "millis", "max_tokens",
                          "usd", "reason", "shares_plan_with"})
        r[k] = Json();
    r["stop_reasons"] = Json::array();
    r["grade"] = "bindable";
    r["duplicate_files"] = Json::array();
    return r;
}

void unbindable(Json& rec, const std::string& reason, const char* status = nullptr) {
    if (status) rec["status"] = status;
    rec["grade"] = "unbindable";
    rec["reason"] = reason;
}

Json dateOf(const Json& utc) {
    if (utc.isString() && utc.asString().size() >= 10) return Json(utc.asString().substr(0, 10));
    return Json();
}

Json get(const Json& o, const char* k) { return o.isObject() ? o[k] : Json(); }

bool isFile(const fs::path& p) {
    guardPath(p);
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}
bool isDir(const fs::path& p) {
    guardPath(p);
    std::error_code ec;
    return fs::is_directory(p, ec);
}
bool existsGuarded(const fs::path& p) {
    guardPath(p);
    std::error_code ec;
    return fs::exists(p, ec);
}

class Loader {
public:
    explicit Loader(Corpus& c) : c_(c) {}

    std::string rel(const fs::path& p) const { return relOf(c_.root, p); }

    std::string hash(const std::string& sid, const fs::path& p) {
        std::string h = sha256Of(p);
        c_.files[sid][rel(p)] = h;
        return h;
    }

    void add(const Json& rec, const Json& raw, const std::string& sid, const std::string& file) {
        const std::string id = rec["id"].asString();
        if (!duplicate(id, raw, sid, file)) {
            c_.byId[id] = rec;
            c_.raw[id] = {raw, file};
        }
    }

    bool duplicate(const std::string& rid, const Json& raw, const std::string& sid, const std::string& file) {
        auto it = c_.byId.find(rid);
        if (it == c_.byId.end()) return false;
        const auto& [first, firstFile] = c_.raw[rid];
        std::vector<std::string> diff;
        if (first.isObject() && raw.isObject())
            for (const auto& [k, v] : first.asObject())
                if (raw.contains(k) && !pyEqual(v, raw[k])) diff.push_back(k);
        if (!diff.empty()) {
            std::string list;
            for (std::size_t i = 0; i < diff.size(); ++i) list += (i ? ", " : "") + diff[i];
            fail("corpus.conflict", "conflicting duplicate " + rid + ": fields " + list + " differ between " + firstFile + " and " + file);
        }
        ++c_.dupCounts[sid];
        Json& files = it->second["duplicate_files"];
        bool known = false;
        for (const auto& f : files.asArray()) known = known || (f.isString() && f.asString() == file);
        if (!known) files.push(file);
        return true;
    }

    void readCalls(const std::string& sid, const fs::path& wire, const Json& arm, const Json& defaultProvider) {
        const std::string file = rel(wire);
        hash(sid, wire);
        std::map<std::string, Json> dispatch, results;
        for (const auto& ev : readJsonl(wire)) {
            const Json e = get(ev, "event");
            if (e.isString() && e.asString() == "dispatch") dispatch[pyStr(ev["id"])] = ev;
            else if (e.isString() && e.asString() == "result") results[pyStr(ev["id"])] = ev;
            else if (e.isString() && e.asString() == "uncertain_not_resent") ++c_.uncertain[sid];
        }
        std::set<std::string> ids;
        for (const auto& [k, v] : dispatch) ids.insert(k);
        for (const auto& [k, v] : results) ids.insert(k);
        for (const auto& cid : ids) {
            const Json d = dispatch.count(cid) ? dispatch[cid] : Json::object();
            const bool hasResult = results.count(cid) > 0;
            Json r = hasResult ? results[cid] : Json::object();
            Json rec = blank("call", "call:" + cid, sid, file);
            rec["provider"] = orElse(d["provider"], defaultProvider);
            rec["model"] = orElse(r["response_model"], d["model"]);
            rec["date"] = dateOf(orElse(d["utc"], r["utc"]));
            rec["arm"] = arm;
            rec["max_tokens"] = d["max_tokens"];
            rec["requests"] = 1;
            if (!hasResult) {
                unbindable(rec, "no_result", "no_result");
                r = Json::object();
                r["id"] = cid;
            } else {
                rec["status"] = truthy(r["ok"]) ? "ok" : "failed";
                rec["input_tokens"] = r["input_tokens"];
                rec["output_tokens"] = r["output_tokens"];
                rec["reasoning_tokens"] = r["reasoning_tokens"];
                rec["millis"] = r["wall_ms"];
                rec["usd"] = r["charged_usd"];
                Json stops = Json::array();
                if (!r["stop_reason"].isNull()) stops.push(r["stop_reason"]);
                rec["stop_reasons"] = stops;
            }
            add(rec, r, sid, file);
        }
        const fs::path res = wire.parent_path() / "result.json";
        if (isFile(res)) {
            hash(sid, res);
            const Json doc = readJson(res);
            const Json results2 = get(orElse(get(doc, "wire"), Json::object()), "results");
            if (results2.isArray())
                for (const auto& r : results2.asArray()) {
                    if (!duplicate("call:" + pyStr(r["id"]), r, sid, rel(res)))
                        fail("corpus.conflict", rel(res) + " holds call " + pyStr(r["id"]) + " that " + file + " does not record");
                }
        }
    }

    Json cell(const std::string& sid, const Json& src, const Json& c, const std::string& file, const fs::path* runDir) {
        const Json arm = c["arm"], prompt = c["prompt"], seed = c["seed"];
        const std::string a = arm.isString() ? arm.asString() : std::string();
        Json provider = src["provider"];
        if (!truthy(provider))
            provider = (a.rfind("claude", 0) == 0 || a == "A4") ? Json("claude") : a.rfind("local", 0) == 0 ? Json("local") : Json();
        Json rec = blank("cell", "cell:MG-286:" + pyStr(arm) + ":" + pyStr(prompt) + ":" + pyStr(seed), sid, file);
        rec["provider"] = provider;
        rec["model"] = c["model"];
        rec["date"] = src["date"];
        rec["arm"] = arm;
        rec["prompt"] = prompt;
        rec["seed"] = seed;
        rec["status"] = c["status"];
        rec["mgl_sha256"] = c["mgl_sha256"];
        rec["midi_sha256"] = c["midi_sha256"];
        rec["stop_reasons"] = c["stop_reasons"].isArray() ? c["stop_reasons"] : Json::array();
        for (const char* k : {"requests", "repairs", "input_tokens", "output_tokens", "reasoning_tokens", "millis", "usd"}) rec[k] = c[k];
        if (a == "A4") {
            unbindable(rec, "a4_refinement_not_replayable");
        } else if (kLlmArms.count(a)) {
            if (runDir) {
                const fs::path plan = *runDir / "mgl" / pathOf(a + "_" + pyStr(prompt) + "_" + pyStr(seed) + ".mgl");
                if (isFile(plan)) {
                    rec["plan_file"] = rel(plan);
                    rec["plan_sha256_ok"] = pyEqual(Json(hash(sid, plan)), c["mgl_sha256"]);
                }
            }
            const bool ok = c["status"].isString() && c["status"].asString() == "ok";
            if (!ok) unbindable(rec, "status_" + pyStr(c["status"]));
            else if (rec["plan_file"].isNull()) unbindable(rec, "plan_missing");
            else if (!truthy(rec["plan_sha256_ok"])) {
                unbindable(rec, "mgl_sha256_mismatch");
                c_.mismatches.push_back(rec["plan_file"].asString());
            }
        }
        return rec;
    }

    void readMg286Run(const std::string& sid, const Json& src, const fs::path& path) {
        const fs::path cells = path / "cells.jsonl";
        hash(sid, cells);
        for (const auto& c : readJsonl(cells)) {
            c_.mg286Prompts.push_back(c["prompt"]);
            add(cell(sid, src, c, rel(cells), &path), c, sid, rel(cells));
        }
        if (isFile(path / "wire.jsonl")) readCalls(sid, path / "wire.jsonl", Json(), src["provider"]);
    }

    void readMg286Report(const std::string& sid, const Json& src, const fs::path& path) {
        hash(sid, path);
        const std::string file = rel(path);
        const Json cells = get(readJson(path), "cells");
        if (!cells.isArray()) return;
        for (const auto& c : cells.asArray()) {
            c_.mg286Prompts.push_back(c["prompt"]);
            const std::string a = c["arm"].isString() ? c["arm"].asString() : std::string();
            if (!kLlmArms.count(a) && a != "A4") {
                c_.offlineReportCells.push_back(c["prompt"]);
            } else if (!duplicate("cell:MG-286:" + pyStr(c["arm"]) + ":" + pyStr(c["prompt"]) + ":" + pyStr(c["seed"]), c, sid, file)) {
                add(cell(sid, src, c, file, nullptr), c, sid, file);
            }
        }
    }

    std::vector<fs::path> rglob(const fs::path& base, const std::string& name) {
        std::vector<fs::path> out;
        std::error_code ec;
        for (fs::recursive_directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec)) {
            guardPath(it->path());
            if (utf8Of(it->path().filename()) == name) out.push_back(it->path());
        }
        sortPaths(out);
        return out;
    }

    void readWireTree(const std::string& sid, const Json& src, const fs::path& path) {
        for (const auto& wire : rglob(path, "wire.jsonl")) {
            std::string armText = relOf(path, wire.parent_path());
            readCalls(sid, wire, armText.empty() ? Json() : Json(armText), src["provider"]);
        }
        for (const auto& meta : rglob(path, "summary.json")) c_.metadata[rel(meta)] = hash(sid, meta);
    }

    std::vector<fs::path> globDir(const fs::path& dir, const std::string& prefix, const std::string& suffix) {
        std::vector<fs::path> out;
        std::error_code ec;
        if (!isDir(dir)) return out;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = utf8Of(it->path().filename());
            if (n.size() >= prefix.size() + suffix.size() && n.rfind(prefix, 0) == 0 &&
                n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0)
                out.push_back(it->path());
        }
        sortPaths(out);
        return out;
    }

    void readMg642Song(const std::string& sid, const Json& src, const fs::path& path) {
        for (const auto& wire : globDir(path, "wire-", ".jsonl")) {
            const std::string stem = utf8Of(wire.stem());
            readCalls(sid, wire, Json(stem.substr(5)), Json());
        }
        for (const char* n : {"stages.json", "summary.json", "preflight.json", "campaign-view.json"})
            if (isFile(path / n)) c_.metadata[rel(path / n)] = hash(sid, path / n);
        const Json pre = readJson(path / "preflight.json");
        std::map<std::string, Json> lanes;
        if (pre["stages"].isArray())
            for (const auto& s : pre["stages"].asArray()) lanes[pyStr(s["key"])] = s["lane"];
        const Json campaign = get(readJson(path / "summary.json"), "campaign_id");
        for (const auto& f : globDir(path / "stages", "", ".json")) {
            const std::string name = utf8Of(f.filename());
            const std::string stem = name.substr(0, name.size() - 5);
            const std::string key = stem.substr(0, stem.find(".turn"));
            const Json lane = lanes.count(key) ? lanes[key] : Json();
            const std::string h = hash(sid, f);
            Json rec = blank("stage", "stage:MG-642:" + pyStr(campaign) + ":" + stem, sid, rel(f));
            rec["arm"] = lane;
            const std::string l = lane.isString() ? lane.asString() : std::string();
            rec["provider"] = l == "claude" ? Json("claude") : l == "qwen" ? Json("local") : Json();
            rec["model"] = l == "claude" ? pre["claude_model"] : l == "qwen" ? pre["qwen_model"] : Json();
            rec["date"] = src["date"];
            const std::string text = readTextLf(f);
            auto parsed = Json::parse(text);
            Json body;
            if (parsed.ok()) {
                body = parsed.value();
                rec["status"] = "json";
            } else {
                rec["status"] = text.rfind("MGL ", 0) == 0 ? "mgl_text" : "text";
            }
            if (stem.find(".refused") != std::string::npos) {
                unbindable(rec, "stage_refused", "refused");
            } else if (body.isObject() && body["usable"].isBool() && !body["usable"].asBool()) {
                unbindable(rec, "stage_unusable", "unusable");
            } else if (body.isObject() && body["files"].isArray()) {
                for (const auto& entry : body["files"].asArray()) {
                    const fs::path target = (path / pathOf(pyStr(entry["name"]))).lexically_normal();
                    if (!isFile(target) || !pyEqual(Json(hash(sid, target)), entry["sha256"])) {
                        unbindable(rec, "stage_file_mismatch");
                        c_.mismatches.push_back(rel(target));
                    }
                }
            }
            Json raw = Json::object();
            raw["sha256"] = h;
            add(rec, raw, sid, rec["file"].asString());
        }
    }

    void readClientSession(const std::string& sid, const Json& src, const fs::path& path) {
        hash(sid, path);
        const Json doc = readJson(path);
        const Json s = orElse(get(doc, "session"), Json::object());
        const Json usage = orElse(s["usage"], Json::object());
        std::vector<std::string> models;
        if (s["modelUsage"].isObject())
            for (const auto& [k, v] : s["modelUsage"].asObject()) models.push_back(k);
        Json rec = blank("session", "session:" + pyStr(s["session_id"]), sid, rel(path));
        rec["provider"] = src["provider"];
        rec["model"] = models.empty() ? Json() : Json(models.front());
        rec["date"] = orElse(doc["recorded"], src["date"]);
        rec["arm"] = "claude-code-mcp-client";
        rec["status"] = s["subtype"];
        rec["input_tokens"] = usage["input_tokens"];
        rec["output_tokens"] = usage["output_tokens"];
        rec["millis"] = s["duration_ms"];
        rec["usd"] = s["total_cost_usd"];
        rec["requests"] = s["num_turns"];
        if (truthy(s["is_error"])) unbindable(rec, "status_" + pyStr(s["subtype"]));
        Json raw = Json::object();
        raw["session_id"] = s["session_id"];
        add(rec, raw, sid, rec["file"].asString());
    }

    void readRunMeta(const std::string& sid, const fs::path& path) { c_.metadata[rel(path)] = hash(sid, path); }

    void read() {
        const Json sources = c_.cfg["sources"];
        std::set<std::string> seen;
        if (sources.isArray())
            for (const auto& src : sources.asArray()) {
                const Json sidJ = src["id"], kindJ = src["kind"];
                const std::string kind = kindJ.isString() ? kindJ.asString() : std::string();
                if (std::find(kKinds.begin(), kKinds.end(), kind) == kKinds.end())
                    fail("corpus.source", "source " + pyRepr(sidJ) + " has unknown kind " + pyRepr(kindJ));
                const std::string sid = pyStr(sidJ);
                if (seen.count(sid)) fail("corpus.source", "source id " + pyRepr(sidJ) + " is listed twice");
                const Json pathJ = src["path"];
                const fs::path path = (c_.root / pathOf(pathJ.isString() ? pathJ.asString() : std::string())).lexically_normal();
                guardPath(path);
                if (!truthy(pathJ) || !existsGuarded(path))
                    fail("corpus.source", "source " + pyRepr(sidJ) + " path " + pyRepr(pathJ) + " does not exist");
                seen.insert(sid);
                c_.sources.emplace_back(sid, src);
                if (kind == "mg286_run") readMg286Run(sid, src, path);
                else if (kind == "mg286_report") readMg286Report(sid, src, path);
                else if (kind == "run_meta") readRunMeta(sid, path);
                else if (kind == "wire_tree") readWireTree(sid, src, path);
                else if (kind == "mg642_song") readMg642Song(sid, src, path);
                else readClientSession(sid, src, path);
            }
        for (auto& [id, rec] : c_.byId) {
            if (rec["model"].isString() && rec["model"].asString().empty()) rec["model"] = Json();
            const bool offline = rec["arm"].isString() && rec["arm"].asString() == "offline";
            const std::string model = truthy(rec["model"]) ? pyStr(rec["model"]) : offline ? "offline" : "unrecorded-model";
            rec["label"] = "recorded " + model + " " + pyStr(rec["date"]);
            std::vector<std::string> dups;
            for (const auto& f : rec["duplicate_files"].asArray()) dups.push_back(f.asString());
            std::sort(dups.begin(), dups.end());
            Json d = Json::array();
            for (const auto& f : dups) d.push(f);
            rec["duplicate_files"] = d;
        }
        // A4 cells sharing a plan with the claude-direct-mgl cell of the same prompt and seed.
        std::vector<std::pair<std::pair<Json, Json>, std::string>> direct;  // ((prompt, seed), id), last one wins
        for (const auto& [id, r] : c_.byId)
            if (r["kind"].asString() == "cell" && r["arm"].isString() && r["arm"].asString() == "claude-direct-mgl")
                direct.push_back({{r["prompt"], r["seed"]}, id});
        for (auto& [id, r] : c_.byId) {
            if (!(r["kind"].asString() == "cell" && r["arm"].isString() && r["arm"].asString() == "A4")) continue;
            const Json* found = nullptr;
            std::string foundId;
            for (const auto& [key, did] : direct)
                if (pyEqual(key.first, r["prompt"]) && pyEqual(key.second, r["seed"])) {
                    found = &c_.byId[did];
                    foundId = did;
                }
            if (found && pyEqual((*found)["mgl_sha256"], r["mgl_sha256"]) && truthy(r["mgl_sha256"])) r["shares_plan_with"] = foundId;
        }
        for (const auto& [id, r] : c_.byId) c_.records.push_back(r);
    }

private:
    Corpus& c_;
};

std::vector<Json> ofKind(const Corpus& c, const std::string& kind) { return recordsOf(c, kind, ""); }

Json outputCaps(const Corpus& c) {
    Json out = Json::object();
    const Json caps = c.cfg["default_output_caps"];
    if (!caps.isObject()) return out;
    for (const auto& [prov, capEntry] : caps.asObject()) {
        const Json capJ = capEntry["tokens"];
        const double cap = capJ.asDouble();
        std::vector<Json> calls, done, stops;
        for (const auto& r : ofKind(c, "call"))
            if (r["provider"].isString() && r["provider"].asString() == prov) calls.push_back(r);
        for (const auto& r : calls)
            if (r["output_tokens"].isInt()) done.push_back(r);
        for (const auto& r : done) {
            bool stop = false;
            for (const auto& s : r["stop_reasons"].asArray()) stop = stop || (s.isString() && kCapStops.count(s.asString()));
            if (stop) stops.push_back(r);
        }
        std::int64_t at = 0, cens = 0;
        for (const auto& r : done)
            if (static_cast<double>(r["output_tokens"].asInt()) >= cap) ++at;
        for (const auto& r : stops) {
            const double mt = truthy(r["max_tokens"]) ? r["max_tokens"].asDouble() : 0.0;
            if (static_cast<double>(r["output_tokens"].asInt()) < cap && mt < cap) ++cens;
        }
        const auto n = static_cast<std::int64_t>(done.size());
        const double lo = n ? pyjson::round(static_cast<double>(at) / static_cast<double>(n), 6) : 0.0;
        const double hi = n ? pyjson::round(static_cast<double>(at + cens) / static_cast<double>(n), 6) : 0.0;
        const char* verdict = lo > kRtC121Threshold ? "upheld" : hi <= kRtC121Threshold ? "not_upheld" : "undetermined";
        std::vector<std::string> mts;
        for (const auto& r : calls) mts.push_back(pyStr(r["max_tokens"]));
        Json e = Json::object();
        e["default_cap"] = capJ;
        e["default_cap_source"] = capEntry["source"];
        e["calls"] = jint(static_cast<std::int64_t>(calls.size()));
        e["calls_with_result"] = jint(n);
        e["cap_stops"] = jint(static_cast<std::int64_t>(stops.size()));
        e["at_or_above_default"] = jint(at);
        e["censored_below_default"] = jint(cens);
        e["share_lower"] = lo;
        e["share_upper"] = hi;
        e["recorded_max_tokens"] = tallyOf(mts);
        e["threshold"] = kRtC121Threshold;
        e["verdict_rt_c12_1"] = verdict;
        out[prov] = e;
    }
    return out;
}

bool isUnder(const fs::path& child, const fs::path& parent) {  // parent in child.parents
    auto c = child.begin(), p = parent.begin();
    std::size_t nc = 0, np = 0;
    for (auto it = child.begin(); it != child.end(); ++it) ++nc;
    for (auto it = parent.begin(); it != parent.end(); ++it) ++np;
    if (np >= nc) return false;
    for (; p != parent.end(); ++p, ++c)
        if (*p != *c) return false;
    return true;
}

Json unlisted(const Corpus& c) {
    std::vector<fs::path> listed;
    for (const auto& [sid, src] : c.sources) listed.push_back((c.root / pathOf(src["path"].asString())).lexically_normal());
    Json out = Json::array();
    const Json roots = c.cfg["scan_roots"];
    if (!roots.isArray()) return out;
    for (const auto& sr : roots.asArray()) {
        const fs::path base = (c.root / pathOf(pyStr(sr))).lexically_normal();
        if (!isDir(base)) continue;
        std::vector<fs::path> entries;
        std::error_code ec;
        for (fs::directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec)) entries.push_back(it->path());
        sortPaths(entries);
        for (const auto& d : entries) {
            if (!isDir(d) || utf8Of(d.filename()).rfind("real-", 0) != 0) continue;
            const fs::path dr = d.lexically_normal();
            bool covered = false;
            for (const auto& l : listed) covered = covered || dr == l || isUnder(dr, l) || isUnder(l, dr);
            if (!covered) out.push(relOf(c.root, d));
        }
    }
    return out;
}

std::string filesSha(const std::map<std::string, std::string>& files) {
    std::string text;
    for (const auto& [p, h] : files) text += p + " " + h + "\n";
    return sha256Hex(text);
}

}  // namespace

Status holdoutGuard(const std::string& path) {
    try {
        guardPath(absoluteOf(path));
        guardPath(pathOf(path));
    } catch (const CorpusError& e) {
        return Status::fail(e.code, e.what());
    }
    return okStatus();
}

Result<Corpus> load(const std::string& root, const std::string& sourcesPath) {
    try {
        Corpus c;
        c.root = absoluteOf(root);
        guardPath(c.root);
        const fs::path sp = sourcesPath.empty() ? c.root / kSourcesFile : absoluteOf(sourcesPath);
        guardPath(sp);
        c.cfg = readJson(sp);
        if (!(c.cfg["schema"].isString() && c.cfg["schema"].asString() == kSourcesSchema))
            fail("corpus.source", utf8Of(sp.filename()) + ": schema " + pyRepr(c.cfg["schema"]) + " is not " + kSourcesSchema);
        Loader(c).read();
        return c;
    } catch (const CorpusError& e) {
        return Result<Corpus>::fail(e.code, e.what());
    }
}

std::vector<Json> recordsOf(const Corpus& c, const std::string& kind, const std::string& source) {
    std::vector<Json> out;
    for (const auto& r : c.records)
        if ((kind.empty() || r["kind"].asString() == kind) && (source.empty() || r["source"].asString() == source)) out.push_back(r);
    return out;
}

std::string fileText(const Json& v) { return pyjson::dumps(v, 1) + "\n"; }

std::vector<std::string> differingKeys(const Json& a, const Json& b) {
    std::set<std::string> keys;
    if (a.isObject())
        for (const auto& [k, v] : a.asObject()) keys.insert(k);
    if (b.isObject())
        for (const auto& [k, v] : b.asObject()) keys.insert(k);
    std::vector<std::string> out;
    for (const auto& k : keys)
        if (!pyEqual(a[k], b[k])) out.push_back(k);
    return out;
}

Json census(const Corpus& c) {
    auto count = [&](const char* field, const std::string& kind) {
        std::vector<std::string> vals;
        for (const auto& r : recordsOf(c, kind, "")) vals.push_back(r[field].isNull() ? std::string("-") : pyStr(r[field]));
        return tallyOf(vals);
    };
    Json bySrcKind = Json::object();
    for (const auto& r : c.records) {
        Json& s = bySrcKind[r["source"].asString()];
        if (!s.isObject()) s = Json::object();
        const std::string k = r["kind"].asString();
        s[k] = jint(s[k].asInt() + 1);
    }
    Json sources = Json::object();
    for (const auto& [sid, src] : c.sources) {
        static const std::map<std::string, std::string> none;
        auto fit = c.files.find(sid);
        const auto& files = fit == c.files.end() ? none : fit->second;
        Json e = Json::object();
        e["kind"] = src["kind"];
        e["path"] = src["path"];
        e["date"] = src["date"];
        e["files"] = jint(static_cast<std::int64_t>(files.size()));
        e["files_sha256"] = filesSha(files);
        e["duplicates_collapsed"] = jint(c.dupCounts.count(sid) ? c.dupCounts.at(sid) : 0);
        e["uncertain_not_resent_events"] = jint(c.uncertain.count(sid) ? c.uncertain.at(sid) : 0);
        e["records"] = bySrcKind.contains(sid) ? bySrcKind[sid] : Json::object();
        sources[sid] = e;
    }
    std::vector<std::string> acceptedArms;
    std::vector<const Json*> a4;
    for (const auto& r : c.records) {
        if (r["kind"].asString() != "cell") continue;
        const std::string arm = r["arm"].isString() ? r["arm"].asString() : std::string();
        if (kLlmArms.count(arm) && r["grade"].asString() == "bindable") acceptedArms.push_back(arm);
        if (arm == "A4") a4.push_back(&r);
    }
    std::set<std::string> mg286;
    for (const auto& p : c.mg286Prompts)
        if (truthy(p)) mg286.insert(pyStr(p));
    Json promptChecks = Json::object();
    Json used = Json::array(), holdUsed = Json::array();
    for (const auto& p : mg286) {
        used.push(p);
        if (p.size() == 4 && p[0] == 'P') {
            const int n = std::atoi(p.c_str() + 1);
            if (n >= 31 && n <= 40 && p.substr(1) == (n < 100 ? "0" : "") + std::to_string(n)) holdUsed.push(p);
        }
    }
    promptChecks["mg286_prompts_used"] = used;
    promptChecks["holdout_prompts_used_by_mg286"] = holdUsed;
    const Json ps = c.cfg["prompt_sets"];
    if (truthy(ps)) {
        const std::string lfSha = sha256LfOf((c.root / pathOf(pyStr(ps["holdout"]))).lexically_normal());
        const Json pre = readJson((c.root / pathOf(pyStr(ps["preregistration"]))).lexically_normal())["holdout_sha256"];
        promptChecks["holdout_sha256_lf"] = lfSha;
        promptChecks["holdout_sha256_preregistered"] = pre;
        promptChecks["holdout_hash_ok"] = pyEqual(Json(lfSha), pre);
        promptChecks["holdout_note"] = "committed and visible prompts: new units, not sealed ones";
    }
    Json sidecars = Json::object();
    if (c.cfg["frozen"].isObject())
        for (const auto& [name, pin] : c.cfg["frozen"].asObject()) {
            const fs::path p = (c.root / kHere / pathOf(name)).lexically_normal();
            Json h = isFile(p) ? Json(sha256LfOf(p)) : Json();
            Json e = Json::object();
            e["sha256_lf"] = h;
            e["pin"] = pin;
            e["pin_ok"] = pyEqual(h, pin);
            sidecars[name] = e;
        }
    Json doc = Json::object();
    doc["schema"] = kCensusSchema;
    doc["loader_version"] = "1";
    doc["basis"] = "recorded data only; 0 USD; no provider contacted; counts, not judgements";
    doc["sources"] = sources;
    Json meta = Json::object();
    for (const auto& [p, h] : c.metadata) meta[p] = h;
    doc["metadata_files"] = meta;
    Json records = Json::object();
    records["total"] = jint(static_cast<std::int64_t>(c.records.size()));
    records["by_kind"] = count("kind", "");
    records["by_provider"] = count("provider", "");
    records["by_model"] = count("model", "");
    records["by_date"] = count("date", "");
    records["by_arm"] = count("arm", "");
    records["by_prompt"] = count("prompt", "cell");
    records["by_seed"] = count("seed", "cell");
    records["by_source"] = bySrcKind;
    doc["records"] = records;
    Json accepted = Json::object();
    accepted["by_arm"] = tallyOf(acceptedArms);
    accepted["total"] = jint(static_cast<std::int64_t>(acceptedArms.size()));
    accepted["definition"] = "LLM-arm cell, status ok, plan file present and equal to its mgl_sha256 (X8)";
    doc["accepted_plans"] = accepted;
    std::set<std::string> mism(c.mismatches.begin(), c.mismatches.end());
    Json mj = Json::array();
    for (const auto& m : mism) mj.push(m);
    doc["hash_mismatches"] = mj;
    std::int64_t bindable = 0;
    std::vector<std::string> reasons;
    for (const auto& r : c.records) {
        if (r["grade"].asString() == "bindable") ++bindable;
        else reasons.push_back(pyStr(r["reason"]));
    }
    Json grades = Json::object();
    grades["bindable"] = jint(bindable);
    grades["unbindable"] = tallyOf(reasons);
    doc["grades"] = grades;
    Json a4j = Json::object();
    std::int64_t sharing = 0;
    std::vector<std::string> notSharing;
    for (const Json* r : a4) {
        if (truthy((*r)["shares_plan_with"])) ++sharing;
        else notSharing.push_back((*r)["id"].asString());
    }
    std::sort(notSharing.begin(), notSharing.end());
    a4j["cells"] = jint(static_cast<std::int64_t>(a4.size()));
    a4j["sharing_mgl_sha256_with_claude_direct_mgl"] = jint(sharing);
    Json ns = Json::array();
    for (const auto& s : notSharing) ns.push(s);
    a4j["not_sharing"] = ns;
    doc["a4"] = a4j;
    std::set<std::string> offlinePrompts;
    for (const auto& p : c.offlineReportCells)
        if (truthy(p)) offlinePrompts.insert(pyStr(p));
    Json roc = Json::object();
    roc["count"] = jint(static_cast<std::int64_t>(c.offlineReportCells.size()));
    Json op = Json::array();
    for (const auto& p : offlinePrompts) op.push(p);
    roc["prompts"] = op;
    doc["report_offline_cells"] = roc;
    doc["output_caps"] = outputCaps(c);
    doc["unlisted_recorded_dirs"] = unlisted(c);
    doc["prompt_checks"] = promptChecks;
    doc["sidecars"] = sidecars;
    return doc;
}

}  // namespace mg::analysis::corpus
