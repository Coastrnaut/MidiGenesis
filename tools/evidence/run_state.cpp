// The shared run state of `mg_evidence run` and its steps (MG-951; see run.h): .mg-run/state.json, the attempts.jsonl
// append (Context._append), rel/short, the child launcher over mg_evidence_poll and the ordered JSON reader the
// renderer uses (MG-952).
#include "run.h"

#include "canonjson.h"
#include "entries/pyjson.h"
#include "experiments.h"
#include "midigenesis/core/platform.h"
#include "proc.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>

namespace mgevidence::run {

namespace {

mg::Json strJson(const fs::path& p) { return mg::Json(pathToUtf8(p)); }
fs::path pathJson(const mg::Json& v) { return v.isString() ? pathFromUtf8(v.asString()) : fs::path(); }

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool componentEq(const fs::path& a, const fs::path& b) {
    if (mg::platform::kCaseInsensitiveFileNames) return lowerAscii(pathToUtf8(a)) == lowerAscii(pathToUtf8(b));
    return a == b;
}

}  // namespace

fs::path stateFile(const fs::path& out) { return out / kStateDir / "state.json"; }

mg::Json stateJson(const State& s) {
    mg::Json j = mg::Json::object();
    j["schema"] = mg::Json("mg.evidence.run_state/1");
    j["root"] = strJson(s.root);
    j["out"] = strJson(s.out);
    j["songs_dir"] = strJson(s.songsDir);
    j["entry"] = mg::Json(s.entry);
    j["number"] = mg::Json(s.number);
    j["mode"] = mg::Json(s.mode);
    j["run_id"] = mg::Json(s.runId);
    j["mock"] = mg::Json(s.mock);
    j["seeds"] = s.seeds;
    mg::Json bins = mg::Json::array();
    for (const auto& [cfg, dir] : s.binDirs) {
        mg::Json pair = mg::Json::array();
        pair.push(mg::Json(cfg));
        pair.push(mg::Json(nativeString(dir)));
        bins.push(pair);
    }
    j["bin_dirs"] = bins;
    j["fixture_manifest"] = s.fixtureManifest;
    j["fallback_active"] = mg::Json(s.fallbackActive);
    j["methods_refused"] = s.methodsRefused;
    j["tool"] = strJson(s.tool);
    j["poller"] = strJson(s.poller);
    j["seq"] = mg::Json(static_cast<std::int64_t>(s.seq));
    j["calls"] = mg::Json(static_cast<std::int64_t>(s.calls));
    j["exclusions"] = mg::Json(static_cast<std::int64_t>(s.exclusions));
    j["song_count"] = mg::Json(static_cast<std::int64_t>(s.songCount));
    j["kept"] = s.kept;
    j["notes"] = s.notes;
    j["cluster_bootstraps"] = s.clusterBootstraps;
    j["inputs_read"] = s.inputsRead;
    j["deviations"] = s.deviations;
    j["technical_failure"] = s.technicalFailure;
    return j;
}

std::optional<State> loadState(const fs::path& out) {
    const auto text = readBytes(stateFile(out));
    if (!text) return std::nullopt;
    const auto j = parseJson(*text);
    if (!j || !j->isObject()) return std::nullopt;
    State s;
    s.root = pathJson((*j)["root"]);
    s.out = pathJson((*j)["out"]);
    s.songsDir = pathJson((*j)["songs_dir"]);
    s.entry = (*j)["entry"].asString();
    s.number = (*j)["number"].asString();
    s.mode = (*j)["mode"].asString();
    s.runId = (*j)["run_id"].asString();
    s.mock = (*j)["mock"].asBool();
    s.seeds = (*j)["seeds"];
    for (const auto& pair : (*j)["bin_dirs"].asArray())
        if (pair.isArray() && pair.size() == 2) s.binDirs.push_back({pair.asArray()[0].asString(), pathJson(pair.asArray()[1])});
    s.fixtureManifest = (*j)["fixture_manifest"];
    s.fallbackActive = (*j)["fallback_active"].asBool();
    s.methodsRefused = (*j)["methods_refused"];
    s.tool = pathJson((*j)["tool"]);
    s.poller = pathJson((*j)["poller"]);
    s.seq = (*j)["seq"].asInt();
    s.calls = (*j)["calls"].asInt();
    s.exclusions = (*j)["exclusions"].asInt();
    s.songCount = (*j)["song_count"].asInt();
    s.kept = (*j)["kept"].isArray() ? (*j)["kept"] : mg::Json::array();
    s.notes = (*j)["notes"].isArray() ? (*j)["notes"] : mg::Json::array();
    s.clusterBootstraps = (*j)["cluster_bootstraps"].isArray() ? (*j)["cluster_bootstraps"] : mg::Json::array();
    s.inputsRead = (*j)["inputs_read"].isArray() ? (*j)["inputs_read"] : mg::Json::array();
    s.deviations = (*j)["deviations"].isArray() ? (*j)["deviations"] : mg::Json::array();
    s.technicalFailure = (*j)["technical_failure"];
    return s;
}

bool saveState(const State& s) {
    std::error_code ec;
    fs::create_directories(s.out / kStateDir, ec);
    return atomicWrite(stateFile(s.out), dumps(stateJson(s), Form::Pretty));
}

void appendAttempt(State& s, mg::Json rec) {
    rec["seq"] = mg::Json(static_cast<std::int64_t>(++s.seq));
    const std::string line = entries::pyDumpsLine(rec) + "\n";
    std::ofstream f(s.out / "attempts.jsonl", std::ios::binary | std::ios::app);
    f.write(line.data(), static_cast<std::streamsize>(line.size()));
}

fs::path resolvePath(const fs::path& p) {
    std::error_code ec;
    const fs::path abs = fs::absolute(p, ec);
    fs::path r = fs::weakly_canonical(abs, ec);
    return ec ? abs.lexically_normal() : r;
}

bool samePath(const fs::path& a, const fs::path& b) {
    const std::string x = pathToUtf8(a), y = pathToUtf8(b);
    return mg::platform::kCaseInsensitiveFileNames ? lowerAscii(x) == lowerAscii(y) : x == y;
}

std::string nativeString(const fs::path& p) {
    std::string s = pathToUtf8(p);
    if (mg::platform::kWindows) std::replace(s.begin(), s.end(), '/', '\\');
    return s;
}

fs::path homePath() {
    if constexpr (mg::platform::kWindows) {
        if (const auto p = mg::platform::getEnv("USERPROFILE"); p && !p->empty()) return pathFromUtf8(*p);
        const auto drive = mg::platform::getEnv("HOMEDRIVE").value_or(""), path = mg::platform::getEnv("HOMEPATH").value_or("");
        return pathFromUtf8(drive + path);
    } else {
        return pathFromUtf8(mg::platform::getEnv("HOME").value_or(""));
    }
}

namespace {
// PurePath.is_relative_to + relative_to: r's components after base (posix form, "." for base itself), or nullopt
std::optional<std::string> relUnder(const fs::path& base, const fs::path& r) {
    auto ri = r.begin();
    for (auto bi = base.begin(); bi != base.end(); ++bi, ++ri) {
        if (bi->empty()) continue;
        if (ri == r.end() || !componentEq(*bi, *ri)) return std::nullopt;
    }
    fs::path rest;
    for (; ri != r.end(); ++ri)
        if (!ri->empty()) rest /= *ri;
    const std::string out = pathToUtf8(rest);
    return out.empty() ? std::string(".") : out;
}
}  // namespace

// Context.rel: an absolute path inside the root, relative to it (posix form); one elsewhere under the home folder as
// ~/<rest> (no home-directory path in the outputs, chore C46a-2); any other value unchanged
std::string relOf(const fs::path& root, const std::string& value) {
    const fs::path p = pathFromUtf8(value);
    if (!p.is_absolute()) return value;
    const fs::path r = resolvePath(p);
    if (auto in = relUnder(root, r)) return *in;
    const fs::path home = homePath();
    if (!home.empty() && home.is_absolute())
        if (auto in = relUnder(resolvePath(home), r)) return *in == "." ? std::string("~/.") : "~/" + *in;
    return value;
}

std::string rootRelOr(const fs::path& root, const std::string& value, const std::string& placeholder) {
    const fs::path p = pathFromUtf8(value);
    if (!p.is_absolute()) return value;
    if (auto in = relUnder(root, resolvePath(p))) return *in;
    return placeholder;
}

// Context.short: rel(), and only the file name for an absolute path outside the root or one under the home folder
std::string shortOf(const fs::path& root, const std::string& value) {
    const std::string v = relOf(root, value);
    const fs::path p = pathFromUtf8(v);
    if (v == "~/.") return "~";  // Path("~/.").name
    if (v.rfind("~/", 0) == 0) return pathToUtf8(pathFromUtf8(v.substr(2)).filename());
    return p.is_absolute() ? pathToUtf8(p.filename()) : v;
}

std::string sha256Path(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_directory(p, ec)) return fileSha256(p).value_or("");
    std::vector<std::pair<std::string, fs::path>> files;  // (sort key, file)
    for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        if (it->is_regular_file(ec)) {
            const std::string rel = relativeUtf8(it->path(), p);
            files.push_back({mg::platform::kCaseInsensitiveFileNames ? lowerAscii(rel) : rel, it->path()});
        }
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::string text;
    for (std::size_t i = 0; i < files.size(); ++i)
        text += (i ? "\n" : "") + fileSha256(files[i].second).value_or("") + "  " + relativeUtf8(files[i].second, p);
    return sha256(text);
}

bool copyAny(const fs::path& src, const fs::path& dest) {
    std::error_code ec;
    if (fs::is_directory(src, ec)) fs::copy(src, dest, fs::copy_options::recursive, ec);
    else fs::copy_file(src, dest, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

std::string utcNow() {
    const std::tm t = mg::platform::utcCalendar(std::time(nullptr));
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02dZ", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour,
                  t.tm_min, t.tm_sec);
    return buf;
}

fs::path binDir(const State& s, const std::string& cfg, bool* found) {
    for (const auto& [c, d] : s.binDirs)
        if (c == cfg) {
            *found = true;
            return d;
        }
    *found = false;
    return {};
}

std::optional<std::string> qtBinOf(const fs::path& folder) {
    std::error_code ec;
    for (const fs::path& cache : {folder.parent_path() / "CMakeCache.txt", folder / "CMakeCache.txt"}) {
        if (!fs::is_regular_file(cache, ec)) continue;
        const auto text = readBytes(cache);
        if (!text) continue;
        for (const auto& raw : splitLf(crlfToLf(*text))) {
            if (raw.rfind("Qt6_DIR:", 0) != 0) continue;
            const auto eq = raw.find('=');
            std::string v = eq == std::string::npos ? "" : raw.substr(eq + 1);
            const char* ws = " \t\r\n\f\v";
            const auto b = v.find_first_not_of(ws);
            v = b == std::string::npos ? "" : v.substr(b, v.find_last_not_of(ws) - b + 1);
            return nativeString(pathFromUtf8(v).parent_path().parent_path().parent_path() / "bin");
        }
    }
    return std::nullopt;
}

bool writeDeviationsPrewrite(const State& s) {
    if (s.deviations.size() == 0) return true;
    std::string text = "# Deviations " + s.entry + "\n";
    for (const auto& d : s.deviations.asArray()) text += "\n- " + (d.isString() ? d.asString() : d.dump());
    // "\n".join(["# Deviations E", ""] + ["- d" ...]) + "\n"
    std::string out = "# Deviations " + s.entry + "\n\n";
    bool first = true;
    for (const auto& d : s.deviations.asArray()) {
        out += (first ? "" : "\n") + std::string("- ") + pyStrO(fromJson(d));
        first = false;
    }
    out += "\n";
    std::error_code ec;
    fs::create_directories(s.out, ec);
    return writeBytes(s.out / "deviations.md", out);
}

Launched launch(const State& s, const Launch& l) {
    Launched r;
    const fs::path dir = s.out / kStateDir;
    std::error_code ec;
    fs::create_directories(dir, ec);
    mg::Json spec = mg::Json::object();
    mg::Json argv = mg::Json::array();
    for (const auto& a : l.argv) argv.push(mg::Json(a));
    spec["argv"] = argv;
    spec["env_set"] = l.envSet.isObject() ? l.envSet : mg::Json();
    spec["path_append"] = l.pathAppend ? mg::Json(*l.pathAppend) : mg::Json();
    spec["cwd"] = l.cwd ? mg::Json(*l.cwd) : mg::Json();
    spec["timeout"] = mg::Json(l.timeout);
    if (l.stdinData) {
        writeBytes(dir / "stdin.bin", *l.stdinData);
        spec["stdin"] = mg::Json(nativeString(dir / "stdin.bin"));
    } else {
        spec["stdin"] = mg::Json();
    }
    const fs::path outFile = dir / "stdout.bin";
    fs::remove(outFile, ec);
    spec["stdout"] = mg::Json(nativeString(outFile));
    const fs::path specFile = dir / "launch.json";
    writeBytes(specFile, dumps(spec, Form::Pretty));
    const ProcResult p = runProgram(nativeString(s.poller), {l.poll ? "run" : "exec", "--spec", nativeString(specFile)},
                                    fs::current_path(ec));
    if (p.rc != 0) {
        r.error = "mg_evidence_poll exit " + std::to_string(p.rc) + ": " + p.err;
        return r;
    }
    const auto report = parseJson(p.out);
    if (!report || !report->isObject()) {
        r.error = "mg_evidence_poll report is not JSON";
        return r;
    }
    r.started = true;
    const mg::Json code = (*report)["exit_code"];
    if (code.isNumber()) r.exit = code.asInt();
    r.out = r.exit ? readBytes(outFile).value_or("") : std::string();
    r.report = *report;
    return r;
}

// ---- ordered JSON (json.loads keeping document order) ---------------------------------------------------------------
const OValue* OValue::get(const std::string& key) const {
    if (!isObject()) return nullptr;
    const auto& o = std::get<OObject>(v);
    for (auto it = o.rbegin(); it != o.rend(); ++it)
        if (it->first == key) return &it->second;
    return nullptr;
}

void OValue::set(const std::string& key, OValue value) {
    if (!isObject()) v = OObject{};
    auto& o = std::get<OObject>(v);
    for (auto& kv : o)
        if (kv.first == key) {
            kv.second = std::move(value);
            return;
        }
    o.push_back({key, std::move(value)});
}

namespace {

struct Reader {
    const std::string& t;
    std::size_t i = 0;
    bool ok = true;
    void ws() {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\n' || t[i] == '\r')) ++i;
    }
    bool lit(const char* s) {
        const std::size_t n = std::char_traits<char>::length(s);
        if (t.compare(i, n, s) != 0) return false;
        i += n;
        return true;
    }
    static void utf8(std::string& out, std::uint32_t cp) {
        if (cp < 0x80) out.push_back(static_cast<char>(cp));
        else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    bool hex4(std::uint32_t& cp) {
        if (i + 4 > t.size()) return false;
        cp = 0;
        for (int k = 0; k < 4; ++k) {
            const char c = t[i++];
            cp <<= 4;
            if (c >= '0' && c <= '9') cp |= static_cast<std::uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') cp |= static_cast<std::uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') cp |= static_cast<std::uint32_t>(c - 'A' + 10);
            else return false;
        }
        return true;
    }
    bool str(std::string& out) {
        ++i;  // opening quote
        while (i < t.size()) {
            const char c = t[i];
            if (c == '"') {
                ++i;
                return true;
            }
            if (c == '\\') {
                if (++i >= t.size()) return false;
                const char e = t[i++];
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        std::uint32_t cp;
                        if (!hex4(cp)) return false;
                        if (cp >= 0xD800 && cp < 0xDC00 && t.compare(i, 2, "\\u") == 0) {
                            const std::size_t save = i;
                            i += 2;
                            std::uint32_t lo;
                            if (hex4(lo) && lo >= 0xDC00 && lo < 0xE000) cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            else i = save;
                        }
                        utf8(out, cp);
                        break;
                    }
                    default: return false;
                }
            } else {
                out.push_back(c);
                ++i;
            }
        }
        return false;
    }
    OValue value(int depth) {
        OValue v;
        ws();
        if (i >= t.size() || depth > 200) {
            ok = false;
            return v;
        }
        const char c = t[i];
        if (c == '{') {
            ++i;
            OObject o;
            ws();
            if (i < t.size() && t[i] == '}') {
                ++i;
                v.v = std::move(o);
                return v;
            }
            for (;;) {
                ws();
                std::string k;
                if (i >= t.size() || t[i] != '"' || !str(k)) {
                    ok = false;
                    return v;
                }
                ws();
                if (i >= t.size() || t[i] != ':') {
                    ok = false;
                    return v;
                }
                ++i;
                OValue x = value(depth + 1);
                if (!ok) return v;
                bool dup = false;
                for (auto& kv : o)
                    if (kv.first == k) {
                        kv.second = std::move(x);
                        dup = true;
                        break;
                    }
                if (!dup) o.push_back({k, std::move(x)});
                ws();
                if (i < t.size() && t[i] == ',') {
                    ++i;
                    continue;
                }
                if (i < t.size() && t[i] == '}') {
                    ++i;
                    break;
                }
                ok = false;
                return v;
            }
            v.v = std::move(o);
            return v;
        }
        if (c == '[') {
            ++i;
            OArray a;
            ws();
            if (i < t.size() && t[i] == ']') {
                ++i;
                v.v = std::move(a);
                return v;
            }
            for (;;) {
                a.push_back(value(depth + 1));
                if (!ok) return v;
                ws();
                if (i < t.size() && t[i] == ',') {
                    ++i;
                    continue;
                }
                if (i < t.size() && t[i] == ']') {
                    ++i;
                    break;
                }
                ok = false;
                return v;
            }
            v.v = std::move(a);
            return v;
        }
        if (c == '"') {
            std::string s;
            if (!str(s)) ok = false;
            v.v = std::move(s);
            return v;
        }
        if (lit("true")) v.v = true;
        else if (lit("false")) v.v = false;
        else if (lit("null")) {
        } else if (lit("NaN")) v.v = std::nan("");
        else if (lit("Infinity")) v.v = HUGE_VAL;
        else if (lit("-Infinity")) v.v = -HUGE_VAL;
        else {
            const std::size_t b = i;
            if (i < t.size() && t[i] == '-') ++i;
            bool isFloat = false;
            while (i < t.size() && ((t[i] >= '0' && t[i] <= '9') || t[i] == '.' || t[i] == 'e' || t[i] == 'E' ||
                                    t[i] == '+' || (t[i] == '-' && (t[i - 1] == 'e' || t[i - 1] == 'E')))) {
                if (t[i] == '.' || t[i] == 'e' || t[i] == 'E') isFloat = true;
                ++i;
            }
            const std::string num = t.substr(b, i - b);
            if (num.empty() || num == "-") {
                ok = false;
                return v;
            }
            try {
                if (isFloat) v.v = std::stod(num);
                else {
                    try {
                        v.v = std::stoll(num);
                    } catch (const std::out_of_range&) {
                        v.v = std::stod(num);
                    }
                }
            } catch (const std::exception&) {
                ok = false;
            }
        }
        return v;
    }
};

}  // namespace

std::optional<OValue> parseOrdered(const std::string& text) {
    Reader r{text};
    OValue v = r.value(0);
    r.ws();
    if (!r.ok || r.i != text.size()) return std::nullopt;
    return v;
}

mg::Json toJson(const OValue& v) {
    switch (v.v.index()) {
        case 1: return mg::Json(std::get<bool>(v.v));
        case 2: return mg::Json(static_cast<std::int64_t>(std::get<long long>(v.v)));
        case 3: return mg::Json(std::get<double>(v.v));
        case 4: return mg::Json(std::get<std::string>(v.v));
        case 5: {
            mg::Json a = mg::Json::array();
            for (const auto& x : std::get<OArray>(v.v)) a.push(toJson(x));
            return a;
        }
        case 6: {
            mg::Json o = mg::Json::object();
            for (const auto& [k, x] : std::get<OObject>(v.v)) o[k] = toJson(x);
            return o;
        }
        default: return mg::Json();
    }
}

OValue fromJson(const mg::Json& j) {
    OValue v;
    if (j.isBool()) v.v = j.asBool();
    else if (j.isInt()) v.v = static_cast<long long>(j.asInt());
    else if (j.isNumber()) v.v = j.asDouble();
    else if (j.isString()) v.v = j.asString();
    else if (j.isArray()) {
        OArray a;
        for (const auto& x : j.asArray()) a.push_back(fromJson(x));
        v.v = std::move(a);
    } else if (j.isObject()) {
        OObject o;
        for (const auto& [k, x] : j.asObject()) o.push_back({k, fromJson(x)});
        v.v = std::move(o);
    }
    return v;
}

}  // namespace mgevidence::run
