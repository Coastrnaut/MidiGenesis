// `mg_evidence run step <kind>` (MG-951): one Context method call of the analysis, ported from run_experiment.py
// Context (studio, _record, _keep_outputs, keep_song, song_path, workspace_import, mcp, legacy, recorded, evidence,
// check, exclude, log) plus `declare` (the analysis's DEVIATIONS, Run.analyze) and `call-log` (call_log_difference).
// Each step reads .mg-run/state.json, appends attempts.jsonl and the recorded listing in the analysis's order, saves
// the state and answers on stdout. Errors the Python Context raises travel as error {type, message}; a missing required
// key of studio output (research condition 10) is a TechnicalFailure, recorded in attempts.jsonl and the state.
#include "run.h"

#include "canonjson.h"
#include "entries/pyjson.h"
#include "entries/recorded.h"
#include "experiments.h"
#include "pyfmt.h"
#include "pyvalue.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <fstream>

namespace mgevidence::run {

namespace {

const char* const kStudioPrograms[] = {"midigenesis_ws", "midigenesis_studio_core"};
const char* const kSongExts[] = {".mid", ".midi"};
const char* const kKeptExts[] = {".mid", ".midi", ".mgl", ".mgproj"};

struct StepError {
    std::string type, message;
};

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

std::vector<std::string> stringList(const mg::Json& v) {
    std::vector<std::string> out;
    if (v.isArray())
        for (const auto& x : v.asArray()) out.push_back(py::str(x));
    return out;
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// Path.suffix and Path.stem of a file name
std::string suffixOf(const fs::path& p) {
    const std::string name = pathToUtf8(p.filename());
    const auto dot = name.rfind('.');
    if (dot == std::string::npos || dot == 0 || dot + 1 == name.size()) return "";
    return name.substr(dot);
}
std::string stemOf(const fs::path& p) {
    const std::string name = pathToUtf8(p.filename());
    const std::string suf = suffixOf(p);
    return name.substr(0, name.size() - suf.size());
}

bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}
bool isDir(const fs::path& p) {
    std::error_code ec;
    return fs::is_directory(p, ec);
}

// re.sub(r"[^A-Za-z0-9._-]+", "-", str(x)); every non-ASCII byte is outside the class, so a run of them is one "-"
std::string cleanName(const mg::Json& v) {
    const std::string s = py::str(v);
    std::string out;
    bool inRun = false;
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        const bool keep = (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9') || u == '.' ||
                          u == '_' || u == '-';
        if (keep) {
            out.push_back(c);
            inRun = false;
        } else if (!inRun) {
            out.push_back('-');
            inRun = true;
        }
    }
    return out;
}

// csv.writer field: None -> "", str() otherwise, QUOTE_MINIMAL with doubled quotes
std::string csvField(const mg::Json& v) {
    const std::string s = v.isNull() ? std::string() : py::str(v);
    if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
    std::string q = "\"";
    for (char c : s) {
        if (c == '"') q += "\"\"";
        else q.push_back(c);
    }
    return q + "\"";
}

std::string csvRow(const std::vector<mg::Json>& fields) {
    std::string line;
    for (std::size_t i = 0; i < fields.size(); ++i) line += (i ? "," : "") + csvField(fields[i]);
    if (fields.size() == 1 && line.empty()) line = "\"\"";
    return line + "\r\n";
}

void appendFile(const fs::path& p, const std::string& data) {
    std::ofstream f(p, std::ios::binary | std::ios::app);
    f.write(data.data(), static_cast<std::streamsize>(data.size()));
}

fs::path songPath(const State& s, const mg::Json& arm, const mg::Json& unit, const mg::Json& seed, const std::string& ext) {
    const fs::path p = s.songsDir / pathFromUtf8(cleanName(arm)) / pathFromUtf8(cleanName(unit) + "_s" + cleanName(seed) + ext);
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    return p;
}

bool isKept(const State& s, const fs::path& resolved) {
    for (const auto& k : s.kept.asArray())
        if (k.isString() && samePath(pathFromUtf8(k.asString()), resolved)) return true;
    return false;
}

// MG-5372: a song that could not be copied or listed ends the run; the record and the reason name it by its place in the
// songs folder.
void songFailure(State& s, const char* source, const std::string& song, const std::string& code, const std::string& text) {
    mg::Json rec = mg::Json::object();
    rec["kind"] = mg::Json("technical_failure");
    rec["source"] = mg::Json(source);
    rec["song"] = mg::Json(song);
    rec["reason"] = mg::Json(code);
    appendAttempt(s, rec);
    if (s.technicalFailure.isNull()) s.technicalFailure = mg::Json(text);
}

// Context.keep_song
std::optional<fs::path> keepSong(State& s, const std::string& pathText, const mg::Json& arm, const mg::Json& unit,
                                 const mg::Json& seed, const mg::Json& model, const mg::Json& command,
                                 const std::vector<std::string>& sources) {
    const fs::path path = resolvePath(pathFromUtf8(pathText));
    if (isKept(s, path) || !pathExists(path)) return std::nullopt;
    fs::path dest = songPath(s, arm, unit, seed, lowerAscii(suffixOf(path)));
    if (!samePath(resolvePath(dest), path)) {
        const fs::path base = dest;
        int n = 2;
        while (pathExists(dest)) {
            dest = base.parent_path() / pathFromUtf8(stemOf(base) + "_" + std::to_string(n) + suffixOf(base));
            ++n;
        }
        if (!copyAny(path, dest)) {
            const std::string song = relativeUtf8(dest, s.songsDir);
            songFailure(s, "song_copy", song, "copy_failed", "the song " + song + " could not be copied into the songs folder");
            return std::nullopt;
        }
    }
    bool midi = false;
    for (const char* e : kSongExts) midi = midi || suffixOf(dest) == e;
    std::vector<std::pair<fs::path, std::string>> kept = {{dest, midi ? "midi" : "source"}};
    for (const auto& srcText : sources) {
        const fs::path src = pathFromUtf8(srcText);
        if (!pathExists(src) || samePath(resolvePath(src), path)) continue;
        const std::string tail = isDir(src) ? ".project" : (suffixOf(src) == ".json" ? ".plan.json" : suffixOf(src));
        const fs::path to = dest.parent_path() / pathFromUtf8(stemOf(dest) + tail);
        if (!pathExists(to)) {
            if (copyAny(src, to)) {
                kept.push_back({to, "source"});
            } else {
                const std::string file = relativeUtf8(to, s.songsDir);
                songFailure(s, "song_copy", file, "copy_failed", "the file " + file + " could not be copied into the songs folder");
            }
        }
    }
    const fs::path index = s.songsDir / "index.csv";
    std::string text;
    if (!pathExists(index))
        text += csvRow({mg::Json("file"), mg::Json("kind"), mg::Json("experiment"), mg::Json("arm"), mg::Json("unit"),
                        mg::Json("seed"), mg::Json("model"), mg::Json("sha256"), mg::Json("command")});
    std::int64_t songs = 0;
    for (const auto& [p, kind] : kept) {
        s.kept.push(mg::Json(pathToUtf8(resolvePath(p))));
        if (kind == "midi") ++songs;
        text += csvRow({mg::Json(relativeUtf8(p, s.songsDir)), mg::Json(kind), mg::Json(s.entry), arm, unit, seed,
                        py::truthy(model) ? model : mg::Json(""), mg::Json(sha256Path(p)), command});
    }
    if (const auto st = mg::platform::appendDurable(index, text); st.ok()) {
        s.songCount += songs;
    } else {
        const std::string song = relativeUtf8(dest, s.songsDir);
        songFailure(s, "songs_index", song, st.error().code,
                    "songs/index.csv could not be written (" + st.error().code + "); the song " + song + " is kept but not listed");
    }
    return dest;
}

// Context._keep_outputs
void keepOutputs(State& s, const std::string& config, const std::string& program, const std::vector<std::string>& args,
                 const mg::Json& request) {
    std::map<std::string, std::string> opts;
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i].rfind("--", 0) == 0) opts[args[i]] = args[i + 1];
    const auto out = opts.find("--out");
    if (out == opts.end() || out->second.empty()) return;
    const std::string suf = lowerAscii(suffixOf(pathFromUtf8(out->second)));
    bool keptExt = false;
    for (const char* e : kKeptExts) keptExt = keptExt || suf == e;
    if (!keptExt) return;
    std::vector<std::string> sources;
    for (const char* k : {"--input", "--project"}) {
        const auto it = opts.find(k);
        if (it == opts.end()) continue;
        const fs::path p = pathFromUtf8(it->second);
        const std::string ps = lowerAscii(suffixOf(p));
        if (isDir(p) || ps == ".mgl" || ps == ".mgproj" || ps == ".json") sources.push_back(it->second);
    }
    mg::Json model("");
    if (request.isObject()) {
        if (py::truthy(request["model"])) model = request["model"];
        else if (py::truthy(request["provider"])) model = request["provider"];
    }
    std::string command = program + " studio";
    for (const auto& a : args) command += " " + shortOf(s.root, a);
    const auto seedIt = opts.find("--seed");
    keepSong(s, out->second, mg::Json(config), mg::Json(stemOf(pathFromUtf8(out->second))),
             mg::Json(seedIt == opts.end() ? std::string("na") : seedIt->second), model, mg::Json(command), sources);
}

mg::Json exitJson(const std::optional<long long>& code) {
    return code ? mg::Json(static_cast<std::int64_t>(*code)) : mg::Json("timeout");
}

// json.loads(stdout.decode("utf-8")) if stdout.strip() else None (None on any failure)
std::optional<mg::Json> envelopeOf(const std::string& out) {
    const auto b = out.find_first_not_of(" \t\n\r\x0b\x0c");
    if (b == std::string::npos) return std::nullopt;
    return parseJson(out);
}

mg::Json shortArgs(const State& s, const std::vector<std::string>& args) {
    mg::Json a = mg::Json::array();
    for (const auto& x : args) a.push(mg::Json(shortOf(s.root, x)));
    return a;
}

// the condition 10 technical failure of a missing required key
void missingKey(State& s, const std::string& key, const std::string& path) {
    mg::Json rec = mg::Json::object();
    rec["kind"] = mg::Json("technical_failure");
    rec["source"] = mg::Json("studio_key");
    rec["key"] = mg::Json(key);
    rec["path"] = mg::Json(path);
    appendAttempt(s, rec);
    if (s.technicalFailure.isNull()) s.technicalFailure = mg::Json("missing_key " + key + " in " + path);
}

std::string pad4(long long n) {
    std::string t = std::to_string(n);
    while (t.size() < 4) t = "0" + t;
    return t;
}

// Context._record (row O10)
std::string record(State& s, const std::string& program, const std::string& config, const std::vector<std::string>& args,
                   const std::optional<long long>& code, const std::string& stdoutBytes) {
    const std::string rel = "recorded/call-" + pad4(s.calls) + ".json";
    std::error_code ec;
    fs::create_directories(s.out / "recorded", ec);
    writeBytes(s.out / pathFromUtf8(rel), stdoutBytes);
    mg::Json line = mg::Json::object();
    line["run_id"] = mg::Json(s.runId);
    line["call"] = mg::Json(static_cast<std::int64_t>(s.calls));
    line["seq"] = mg::Json(static_cast<std::int64_t>(s.seq));
    line["path"] = mg::Json(rel);
    line["sha256"] = mg::Json(sha256(stdoutBytes));
    line["program"] = mg::Json(program);
    line["config"] = mg::Json(config);
    mg::Json argv = mg::Json::array();
    argv.push(mg::Json(program));
    argv.push(mg::Json("studio"));
    for (const auto& a : args) argv.push(mg::Json(shortOf(s.root, a)));
    line["argv"] = argv;
    line["exit"] = exitJson(code);
    appendFile(s.out / pathFromUtf8(kRecordedIndex), entries::pyDumpsLine(line) + "\n");
    return rel;
}

fs::path folderOf(const State& s, const mg::Json& config) {
    bool found = false;
    const fs::path d = binDir(s, py::str(config), &found);
    if (!found || !config.isString()) throw StepError{"RuntimeError", "no binaries for configuration " + py::str(config)};
    return d;
}

std::string answerFile(const State& s, const std::string& data) {
    const fs::path p = s.out / kStateDir / "answer.bin";
    writeBytes(p, data);
    return nativeString(p);
}

double timeoutOf(const mg::Json& call, double def) { return call["timeout"].isNumber() ? call["timeout"].asDouble() : def; }

void needStarted(const Launched& l) {
    if (!l.started) throw StepError{"FileNotFoundError", l.error};
}

// Context.studio
mg::Json studioStep(State& s, const mg::Json& call) {
    const mg::Json& program = call["program"];
    bool allowed = false;
    for (const char* p : kStudioPrograms) allowed = allowed || program == mg::Json(p);
    if (!allowed) throw StepError{"ValueError", "program " + py::repr(program) + " is not a studio CLI program"};
    const fs::path folder = folderOf(s, call["config"]);
    const std::string prog = program.asString(), config = call["config"].asString();
    const std::vector<std::string> args = stringList(call["args"]);
    Launch l;
    l.argv = {nativeString(exePath(folder, prog)), "studio"};
    l.argv.insert(l.argv.end(), args.begin(), args.end());
    if (std::find(l.argv.begin(), l.argv.end(), "--json") == l.argv.end()) l.argv.push_back("--json");
    if (call["request_given"].asBool()) {
        if (std::find(l.argv.begin(), l.argv.end(), "--request") == l.argv.end()) {
            l.argv.push_back("--request");
            l.argv.push_back("-");
        }
        l.stdinData = entries::pyDumpsLine(call["request"]);
    }
    ++s.calls;
    l.pathAppend = qtBinOf(folder);
    l.envSet = call["env"];
    l.timeout = timeoutOf(call, 300);
    const bool poll = call["poll"].asBool();
    l.poll = poll;
    if (!poll && call["cwd"].isString()) l.cwd = call["cwd"].asString();
    const Launched r = launch(s, l);
    needStarted(r);
    mg::Json answer = mg::Json::object();
    mg::Json polled;
    if (poll) {
        polled = mg::Json::object();
        for (const char* k : {"method", "interval_ms", "samples", "achieved_interval_ms", "bound_method", "bound_interval_ms",
                              "bound_sweeps", "endpoints"})
            polled[k] = r.report[k];
        if (r.report.contains("error")) polled["error"] = r.report["error"];
        const mg::Json& retries = r.report["poller_start"]["retries"];
        if (retries.isArray() && retries.size() > 0) {
            std::string first2;
            for (std::size_t i = 0; i < args.size() && i < 2; ++i) first2 += (i ? " " : "") + shortOf(s.root, args[i]);
            std::string joined;
            for (const auto& x : retries.asArray()) joined += (joined.empty() ? "" : "; ") + py::str(x);
            s.notes.push(mg::Json("poller start retried in studio call " + std::to_string(s.calls) + " (" + prog + " " +
                                  first2 + "): " + joined));
        }
        answer["last_poll"] = polled;
    }
    const auto envelope = envelopeOf(r.out);
    mg::Json rec = mg::Json::object();
    rec["kind"] = mg::Json("call");
    rec["program"] = mg::Json(prog);
    rec["config"] = mg::Json(config);
    rec["args"] = shortArgs(s, args);
    rec["exit"] = exitJson(r.exit);
    const bool isObj = envelope && envelope->isObject();
    rec["ok"] = isObj ? (*envelope)["ok"] : mg::Json();
    const mg::Json err = isObj ? (*envelope)["error"] : mg::Json();
    rec["error_code"] = err.isObject() ? err["code"] : mg::Json();
    rec["envelope_sha256"] = r.out.empty() ? mg::Json() : mg::Json(sha256(r.out));
    if (call["perturb"].asBool()) {
        mg::Json pert = mg::Json::object();
        pert["label"] = call["label"];
        std::vector<std::string> names;
        if (call["env"].isObject())
            for (const auto& [k, v] : call["env"].asObject()) names.push_back(k);
        std::sort(names.begin(), names.end());
        pert["env"] = strings(names);
        pert["cwd"] = mg::Json(call["cwd_flag"].asBool());
        rec["perturbation"] = pert;
    }
    if (poll) {
        rec["endpoints"] = polled["endpoints"];
        mg::Json p = mg::Json::object();
        for (const auto& [k, v] : polled.asObject())
            if (k != "endpoints" && k != "method" && k != "bound_method") p[k] = v;
        rec["poll"] = p;
        rec["poller_start_attempts"] = r.report["poller_start"]["attempts"];
    }
    appendAttempt(s, rec);
    const std::string rel = record(s, prog, config, args, r.exit, r.out);
    if (envelope && (!envelope->isObject() || !envelope->contains("ok"))) missingKey(s, "ok", rel);
    if (call["keep"].asBool()) keepOutputs(s, config, prog, args, call["request"]);
    answer["exit"] = r.exit ? mg::Json(static_cast<std::int64_t>(*r.exit)) : mg::Json();
    answer["recorded"] = mg::Json(rel);
    if (!s.technicalFailure.isNull()) throw StepError{"TechnicalFailure", s.technicalFailure.asString()};
    return answer;
}

// Context.workspace_import
mg::Json setupStep(State& s, const mg::Json& call) {
    const fs::path folder = folderOf(s, call["config"]);
    const std::string source = py::str(call["source"]), into = py::str(call["into"]), seed = py::str(call["seed"]);
    Launch l;
    l.argv = {nativeString(exePath(folder, "midigenesis_ws")), "import", source, "--into", into, "--format", "mgl",
              "--seed", seed, "--json"};
    l.pathAppend = qtBinOf(folder);
    l.timeout = 300;
    const Launched r = launch(s, l);
    needStarted(r);
    const auto envelope = envelopeOf(r.out);
    const bool isObj = envelope && envelope->isObject();
    mg::Json rec = mg::Json::object();
    rec["kind"] = mg::Json("setup");
    rec["program"] = mg::Json("midigenesis_ws");
    rec["config"] = call["config"];
    rec["args"] = strings({"import", shortOf(s.root, source), "--into", shortOf(s.root, into), "--format", "mgl", "--seed", seed});
    rec["exit"] = exitJson(r.exit);
    rec["ok"] = isObj ? (*envelope)["ok"] : mg::Json();
    const mg::Json err = isObj ? (*envelope)["error"] : mg::Json();
    rec["error_code"] = err.isObject() ? err["code"] : mg::Json();
    rec["envelope_sha256"] = r.out.empty() ? mg::Json() : mg::Json(sha256(r.out));
    appendAttempt(s, rec);
    if (envelope && (!isObj || !envelope->contains("ok")))
        missingKey(s, "ok", "midigenesis_ws import (attempt " + std::to_string(s.seq) + ")");
    mg::Json answer = mg::Json::object();
    answer["exit"] = r.exit ? mg::Json(static_cast<std::int64_t>(*r.exit)) : mg::Json();
    answer["stdout"] = mg::Json(answerFile(s, r.out));
    if (!s.technicalFailure.isNull()) throw StepError{"TechnicalFailure", s.technicalFailure.asString()};
    return answer;
}

// Context.mcp
mg::Json mcpStep(State& s, const mg::Json& call) {
    const fs::path folder = folderOf(s, call["config"]);
    const mg::Json calls = call["calls"].isArray() ? call["calls"] : mg::Json::array();
    const std::vector<std::string> grants = stringList(call["grants"]);
    std::string data;
    {
        mg::Json init = mg::Json::object();
        init["jsonrpc"] = mg::Json("2.0");
        init["id"] = mg::Json(1);
        init["method"] = mg::Json("initialize");
        mg::Json params = mg::Json::object();
        params["protocolVersion"] = mg::Json("2025-06-18");
        params["capabilities"] = mg::Json::object();
        params["clientInfo"]["name"] = mg::Json("r6-runner");
        params["clientInfo"]["version"] = mg::Json(kRunnerVersion);
        init["params"] = params;
        mg::Json note = mg::Json::object();
        note["jsonrpc"] = mg::Json("2.0");
        note["method"] = mg::Json("notifications/initialized");
        data = entries::pyDumpsLine(init) + "\n" + entries::pyDumpsLine(note);
        std::int64_t id = 2;
        for (const auto& c : calls.asArray()) {
            mg::Json m = mg::Json::object();
            m["jsonrpc"] = mg::Json("2.0");
            m["id"] = mg::Json(id++);
            m["method"] = mg::Json("tools/call");
            m["params"]["name"] = c.asArray()[0];
            m["params"]["arguments"] = c.asArray()[1];
            data += "\n" + entries::pyDumpsLine(m);
        }
        data += "\n";
    }
    Launch l;
    l.argv = {nativeString(exePath(folder, "midigenesis_ws_mcp")), "--workspace", py::str(call["workspace"])};
    l.argv.insert(l.argv.end(), grants.begin(), grants.end());
    l.argv.push_back("--quiet");
    l.stdinData = data;
    l.pathAppend = qtBinOf(folder);
    l.timeout = timeoutOf(call, 300);
    const Launched r = launch(s, l);
    needStarted(r);
    std::map<std::int64_t, std::pair<mg::Json, std::string>> answers;
    for (const auto& line : pySplitlines(r.out)) {
        const auto msg = parseJson(line);
        if (!msg || !msg->isObject() || !(*msg)["id"].isInt()) continue;
        const std::int64_t id = (*msg)["id"].asInt();
        if (id >= 2) answers[id - 2] = {*msg, line};
    }
    mg::Json out = mg::Json::array();
    for (std::size_t i = 0; i < calls.size(); ++i) {
        const auto it = answers.find(static_cast<std::int64_t>(i));
        mg::Json res;
        std::string raw;
        if (it != answers.end()) {
            const mg::Json& msg = it->second.first;
            raw = it->second.second;
            const mg::Json r0 = msg["result"];
            const mg::Json rr = py::truthy(r0) && r0.isObject() ? r0 : mg::Json::object();
            std::string text;
            if (rr["content"].isArray()) {
                bool first = true;
                for (const auto& c : rr["content"].asArray())
                    if (c.isObject()) {
                        text += (first ? "" : " ") + (c.contains("text") ? py::str(c["text"]) : std::string());
                        first = false;
                    }
            }
            const bool hasError = msg.contains("error");
            if (hasError) {
                const mg::Json e = msg["error"];
                if (!e.isObject() || !e.contains("message"))
                    missingKey(s, "error.message", "midigenesis_ws_mcp answer " + std::to_string(i + 2));
                text = e.isObject() && e.contains("message") ? py::str(e["message"]) : std::string();
            } else if (rr.size() > 0 && !rr.contains("isError")) {
                missingKey(s, "result.isError", "midigenesis_ws_mcp answer " + std::to_string(i + 2));
            }
            const bool ok = !hasError && !py::truthy(rr["isError"]);
            mg::Json code;
            if (!ok) {
                const auto colon = text.find(':');
                std::string w = colon == std::string::npos ? "mcp.protocol" : text.substr(0, colon);
                if (colon != std::string::npos) w = pyStrip(w);
                code = mg::Json(w);
            }
            res = mg::Json::object();
            res["ok"] = mg::Json(ok);
            res["error_code"] = code;
            res["text"] = mg::Json(text);
            res["raw"] = mg::Json(raw);
        }
        mg::Json rec = mg::Json::object();
        rec["kind"] = mg::Json("mcp");
        rec["program"] = mg::Json("midigenesis_ws_mcp");
        rec["config"] = call["config"];
        rec["tool"] = calls.asArray()[i].asArray()[0];
        rec["grants"] = strings(grants);
        rec["exit"] = exitJson(r.exit);
        rec["ok"] = res.isNull() ? mg::Json() : res["ok"];
        rec["error_code"] = res.isNull() ? mg::Json() : res["error_code"];
        rec["answer_sha256"] = raw.empty() ? mg::Json() : mg::Json(sha256(raw));
        appendAttempt(s, rec);
        out.push(res);
    }
    mg::Json answer = mg::Json::object();
    answer["exit"] = r.exit ? mg::Json(static_cast<std::int64_t>(*r.exit)) : mg::Json();
    answer["answers"] = out;
    if (!s.technicalFailure.isNull()) throw StepError{"TechnicalFailure", s.technicalFailure.asString()};
    return answer;
}

// Context.legacy
mg::Json legacyStep(State& s, const mg::Json& call) {
    const fs::path folder = folderOf(s, call["config"]);
    const std::vector<std::string> args = stringList(call["args"]);
    Launch l;
    l.argv = {nativeString(exePath(folder, "midigenesis"))};
    l.argv.insert(l.argv.end(), args.begin(), args.end());
    l.pathAppend = qtBinOf(folder);
    l.timeout = timeoutOf(call, 900);
    const Launched r = launch(s, l);
    needStarted(r);
    mg::Json rec = mg::Json::object();
    rec["kind"] = mg::Json("legacy");
    rec["program"] = mg::Json("midigenesis");
    rec["config"] = call["config"];
    rec["args"] = shortArgs(s, args);
    rec["exit"] = exitJson(r.exit);
    rec["stdout_sha256"] = r.out.empty() ? mg::Json() : mg::Json(sha256(r.out));
    appendAttempt(s, rec);
    mg::Json answer = mg::Json::object();
    answer["exit"] = r.exit ? mg::Json(static_cast<std::int64_t>(*r.exit)) : mg::Json();
    answer["stdout"] = mg::Json(answerFile(s, r.out));
    return answer;
}

// Context.evidence (MG-930 D1): mg_evidence <args> --json from the release configuration's folder (never another one)
mg::Json evidenceStep(State& s, const mg::Json& call) {
    bool found = false;
    fs::path folder = binDir(s, "release", &found);
    if (!found) {
        // MG-769 amendment 001 (FZ-01 F4): a registered run takes only the release folder's mg_evidence; dry and
        // test runs keep the first configuration's folder
        if (s.mode == "registered") throw StepError{"RuntimeError", "no release configuration folder for mg_evidence"};
        if (s.binDirs.empty()) throw StepError{"RuntimeError", "no binaries for mg_evidence"};
        folder = s.binDirs.front().second;
    }
    const std::vector<std::string> args = stringList(call["args"]);
    Launch l;
    l.argv = {nativeString(exePath(folder, "mg_evidence"))};
    l.argv.insert(l.argv.end(), args.begin(), args.end());
    l.argv.push_back("--json");
    l.timeout = timeoutOf(call, 900);
    const Launched r = launch(s, l);
    needStarted(r);
    const auto envelope = envelopeOf(r.out);
    mg::Json rec = mg::Json::object();
    rec["kind"] = mg::Json("analysis");
    rec["program"] = mg::Json("mg_evidence");
    rec["args"] = shortArgs(s, args);
    rec["exit"] = exitJson(r.exit);
    rec["envelope_sha256"] = r.out.empty() ? mg::Json() : mg::Json(sha256(r.out));
    appendAttempt(s, rec);
    const bool analyze = args.size() >= 2 && args[0] == "entry" && args[1] == "analyze";
    if (r.exit && *r.exit == 0 && analyze && envelope) {
        const mg::Json result = (*envelope)["result"];
        for (const auto& x : result["exclusions"].asArray()) {
            ++s.exclusions;
            mg::Json e = mg::Json::object();
            e["kind"] = mg::Json("exclusion");
            e["unit"] = x["unit"];
            e["reason"] = x["reason"];
            appendAttempt(s, e);
        }
        for (const auto& t : result["technical_failures"].asArray()) appendAttempt(s, t);
        for (const auto& c : result["cluster_bootstraps"].asArray()) s.clusterBootstraps.push(c);
        for (const auto& c : result["stats_calls"].asArray()) {  // MG-706: as stats.CALLS logs them (Context.evidence)
            mg::Json st = mg::Json::object();
            st["kind"] = mg::Json("stats");
            st["function"] = c["function"];
            st["method"] = c["method"];
            appendAttempt(s, st);
        }
        // MG-943 T003: the studio-written run files the analysis read (`result.get("inputs_read") or []`); a path
        // outside the run folder never gets here: `entry analyze` refuses it with exit 7 entry.refused.outside_run.
        if (result["inputs_read"].isArray())
            for (const auto& x : result["inputs_read"].asArray()) s.inputsRead.push(x);
    } else if (r.exit && *r.exit == 5 && envelope && py::truthy(*envelope)) {
        const mg::Json code = (*envelope)["error"]["code"];
        if (code == mg::Json("entry.validation.missing_key") || code == mg::Json("entry.validation.key_type")) {
            mg::Json t = mg::Json::object();
            t["kind"] = mg::Json("technical_failure");
            t["source"] = mg::Json("studio_output");
            t["reason"] = code;
            t["detail"] = (*envelope)["error"]["message"];
            appendAttempt(s, t);
        }
    }
    mg::Json answer = mg::Json::object();
    answer["exit"] = r.exit ? mg::Json(static_cast<std::int64_t>(*r.exit)) : mg::Json();
    answer["stdout"] = mg::Json(answerFile(s, r.out));
    return answer;
}

mg::Json ctxBlock(const State& s) {
    mg::Json c = mg::Json::object();
    c["seq"] = mg::Json(static_cast<std::int64_t>(s.seq));
    c["calls"] = mg::Json(static_cast<std::int64_t>(s.calls));
    c["exclusions"] = mg::Json(static_cast<std::int64_t>(s.exclusions));
    c["song_count"] = mg::Json(static_cast<std::int64_t>(s.songCount));
    c["notes"] = s.notes;
    return c;
}

}  // namespace

StepAnswer runStep(const std::string& kind, const fs::path& out, const mg::Json& call) {
    auto loaded = loadState(out);
    if (!loaded) throw EvidenceError(kExitIo, "evidence.io.state", "run state " + std::string(kStateDir) + "/state.json unreadable");
    State s = *loaded;
    StepAnswer a;
    mg::Json answer = mg::Json::object();
    try {
        if (kind == "studio") answer = studioStep(s, call);
        else if (kind == "setup") answer = setupStep(s, call);
        else if (kind == "mcp") answer = mcpStep(s, call);
        else if (kind == "legacy") answer = legacyStep(s, call);
        else if (kind == "evidence") answer = evidenceStep(s, call);
        else if (kind == "check") {
            mg::Json rec = mg::Json::object();
            rec["kind"] = mg::Json("check");
            rec["step"] = call["step"];
            rec["status"] = call["status"];
            rec["detail"] = call.contains("detail") ? call["detail"] : mg::Json("");
            appendAttempt(s, rec);
        } else if (kind == "exclude") {
            ++s.exclusions;
            mg::Json rec = mg::Json::object();
            rec["kind"] = mg::Json("exclusion");
            rec["unit"] = call["unit"];
            rec["reason"] = call["reason"];
            appendAttempt(s, rec);
        } else if (kind == "note") {
            s.notes.push(call["text"]);
        } else if (kind == "declare") {
            for (const auto& d : call["deviations"].asArray()) {
                bool have = false;
                for (const auto& x : s.deviations.asArray()) have = have || py::eq(x, d);
                if (!have) s.deviations.push(d);
            }
            if (!writeDeviationsPrewrite(s)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write deviations.md");
        } else if (kind == "song-path") {
            const fs::path p = songPath(s, call["arm"], call["unit"], call["seed"],
                                        call["ext"].isString() ? call["ext"].asString() : std::string(".mid"));
            answer["path"] = mg::Json(nativeString(p));
        } else if (kind == "keep-song") {
            const auto dest = keepSong(s, py::str(call["path"]), call["arm"], call["unit"], call["seed"], call["model"],
                                       call.contains("command") ? call["command"] : mg::Json(""), stringList(call["sources"]));
            answer["path"] = dest ? mg::Json(nativeString(*dest)) : mg::Json();
            if (!s.technicalFailure.isNull()) throw StepError{"TechnicalFailure", s.technicalFailure.asString()};  // MG-5372
        } else if (kind == "recorded") {
            const std::string path = py::str(call["path"]);
            entries::RecordedInputs rin(s.out, s.runId);
            const auto r = rin.readPath(path);
            if (r.bytes) {
                answer["path"] = mg::Json(nativeString(s.out / pathFromUtf8(path)));
            } else {
                mg::Json rec = mg::Json::object();
                rec["kind"] = mg::Json("technical_failure");
                rec["source"] = mg::Json("recorded_input");
                rec["path"] = mg::Json(path);
                rec["reason"] = mg::Json(r.reason);
                appendAttempt(s, rec);
                answer["path"] = mg::Json();
            }
        } else if (kind == "call-log") {
            entries::RecordedInputs rin(s.out, s.runId);
            std::vector<mg::Json> expected;
            for (const auto& c : call["expected"].asArray()) expected.push_back(c);
            answer["difference"] = entries::callLogDifference(expected, rin.lines());
        } else {
            throw EvidenceError(kExitUsage, "evidence.usage.step", "unknown run step " + kind);
        }
    } catch (const StepError& e) {
        mg::Json err = mg::Json::object();
        err["type"] = mg::Json(e.type);
        err["message"] = mg::Json(e.message);
        answer["error"] = err;
        a.exit = kExitValidation;
    }
    if (!saveState(s)) throw EvidenceError(kExitIo, "evidence.io.state", "cannot write the run state");
    answer["schema"] = mg::Json(kStepSchema);
    answer["kind"] = mg::Json(kind);
    answer["ctx"] = ctxBlock(s);
    a.answer = answer;
    return a;
}

}  // namespace mgevidence::run
