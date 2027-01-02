// The operator's children (MG-956/957; port of scripts/experiments/studio.py TEMPLATES, fill, qt_env, run_child,
// keep_blob, scratch_hashes, note_inputs, version_records and preset_for). Children start through
// `mg_evidence_poll exec --spec FILE` (argv list, no shell, working folder, environment, timeout). See op.h.
#include "op.h"

#include "canonjson.h"
#include "experiments.h"
#include "proc.h"
#include "run.h"
#include "secret.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <fstream>
#include <map>
#include <random>

namespace mgevidence::op {

namespace {

constexpr const char* kRunner = "{repo}/scripts/experiments/run_experiment.py";

std::string lowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Path sort order of Python (PurePath.__lt__): the parts compared in order, case-folded on Windows.
std::vector<std::string> sortParts(const std::string& rel) {
    std::string s = mg::platform::kCaseInsensitiveFileNames ? lowerAscii(rel) : rel;
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        const auto k = s.find('/', start);
        parts.push_back(s.substr(start, k == std::string::npos ? std::string::npos : k - start));
        if (k == std::string::npos) break;
        start = k + 1;
    }
    return parts;
}

using FileState = std::map<std::string, std::pair<std::uintmax_t, long long>>;

std::vector<std::string> filesUnder(const fs::path& folder) {
    std::vector<std::string> rel;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return rel;
    try {
        for (const auto& f : listAll(folder))  // MG-5003
            if (f.regular) rel.push_back(pathToUtf8(f.path.lexically_relative(folder)));
    } catch (const EvidenceError& e) {
        throw OpError("io", "op.io.list", e.what());
    }
    return rel;
}

FileState filesIn(const fs::path& folder) {
    FileState st;
    for (const auto& rel : filesUnder(folder)) {
        std::error_code ec;
        const fs::path p = folder / pathFromUtf8(rel);
        const auto size = fs::file_size(p, ec);
        const auto t = fs::last_write_time(p, ec);
        st[rel] = {size, static_cast<long long>(t.time_since_epoch().count())};
    }
    return st;
}

mg::Json scratchState(const Session& s) {
    const fs::path path = s.dir / "scratch-state.json";
    if (isFile(path)) {
        const auto text = readBytes(path);
        if (auto doc = text ? parseJson(*text) : std::nullopt) return *doc;
        throw std::runtime_error("scratch-state.json is not JSON");
    }
    mg::Json st = mg::Json::object();
    st["children"] = mg::Json(0);
    st["files"] = mg::Json::object();
    return st;
}

void noteInputs(const Session& s, const fs::path& cwd) {
    const mg::Json state = scratchState(s);
    std::string lines;
    for (const auto& [path, digest] : scratchHashes(cwd)) {
        if (state["files"][path] == mg::Json(digest)) continue;
        keepBlob(s, readBytes(cwd / pathFromUtf8(path)).value_or(""));
        mg::Json rec = mg::Json::object();
        rec["after_children"] = state["children"];
        rec["path"] = path;
        rec["sha256"] = digest;
        lines += canonical(rec) + "\n";
    }
    if (lines.empty()) return;
    std::ofstream f(s.dir / "inputs.jsonl", std::ios::binary | std::ios::app);
    f << lines;
}

// qt_env: the build tree's Qt bin folder (str(Path(Qt6_DIR).parents[2] / "bin")) from the first CMakeCache.txt of the
// binary folder, its parent or its grandparent that names it; nullopt when none does (PATH unchanged).
std::optional<std::string> qtBin(const fs::path& bin) {
    for (const fs::path& folder : {bin, bin.parent_path(), bin.parent_path().parent_path()}) {
        const fs::path cache = folder / "CMakeCache.txt";
        if (!isFile(cache)) continue;
        const auto text = readBytes(cache);
        for (const auto& line : splitLinesText(text.value_or(""))) {
            if (line.rfind("Qt6_DIR:", 0) != 0) continue;
            const auto eq = line.find('=');
            std::string v = eq == std::string::npos ? "" : line.substr(eq + 1);
            const char* ws = " \t\r\n\f\v";
            const auto b = v.find_first_not_of(ws);
            v = b == std::string::npos ? "" : v.substr(b, v.find_last_not_of(ws) - b + 1);
            return run::nativeString(pathFromUtf8(v).parent_path().parent_path().parent_path() / "bin");
        }
    }
    return std::nullopt;
}

struct Started {
    bool started = false;
    std::string missing;  // not started: the program that is not there, when that is known to be the launcher
    std::optional<long long> exit;
    std::string out, err;
};

fs::path launchFolder() {
    static std::atomic<unsigned> counter{0};
    std::random_device rd;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    std::error_code ec;
    const fs::path d = fs::temp_directory_path(ec) /
                       ("mg-op-" + std::to_string(rd()) + "-" + std::to_string(stamp) + "-" + std::to_string(++counter));
    fs::create_directories(d, ec);
    return d;
}

Started startChild(const std::vector<std::string>& argv, const fs::path& cwd, const std::optional<std::string>& qt) {
    Started r;
    const fs::path launcher = exePath(programDir(), "mg_evidence_poll");
    if (!programDir().empty() && !isFile(launcher)) {  // a bare name is looked up on PATH
        r.missing = pathToUtf8(launcher.filename());
        return r;
    }
    const fs::path tmp = launchFolder();
    mg::Json spec = mg::Json::object();
    mg::Json args = mg::Json::array();
    for (const auto& a : argv) args.push(mg::Json(a));
    spec["argv"] = args;
    if (qt) {
        mg::Json env = mg::Json::object();
        const std::string sep = mg::platform::kWindows ? ";" : ":";
        env["PATH"] = *qt + sep + mg::platform::getEnv("PATH").value_or("");
        spec["env_set"] = env;
    } else {
        spec["env_set"] = mg::Json();
    }
    spec["path_append"] = mg::Json();
    spec["cwd"] = run::nativeString(cwd);
    spec["stdin"] = mg::Json();
    spec["stdout"] = pathToUtf8(tmp / "stdout.bin");
    spec["stderr"] = pathToUtf8(tmp / "stderr.bin");
    spec["timeout"] = mg::Json(kChildTimeout);
    writeBytes(tmp / "launch.json", dumps(spec, Form::Pretty));
    std::error_code ec;
    const ProcResult p = runProgram(pathToUtf8(launcher),
                                    {"exec", "--spec", pathToUtf8(tmp / "launch.json")}, fs::current_path(ec));
    const auto report = p.rc == 0 ? parseJson(p.out) : std::nullopt;
    if (report && report->isObject()) {
        r.started = true;
        if ((*report)["exit_code"].isNumber()) r.exit = (*report)["exit_code"].asInt();
        r.out = readBytes(tmp / "stdout.bin").value_or("");
        r.err = readBytes(tmp / "stderr.bin").value_or("");
    }
    fs::remove_all(tmp, ec);
    return r;
}

std::string baseName(const std::string& p) {
    const auto k = p.find_last_of("/\\");
    return k == std::string::npos ? p : p.substr(k + 1);
}

}  // namespace

const std::vector<std::pair<std::string, std::vector<std::string>>>& templates() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> t = {
        {"catalog", {"{bin}/{program}", "studio", "--help", "--json"}},
        {"version", {"{bin}/{program}", "--version", "--json"}},
        {"studio", {"{bin}/{program}", "studio", "{words}", "{options}", "--json"}},
        {"runner-dry-run",
         {"{python}", "-I", kRunner, "{entry}", "--dry-run", "--dev-bin", "{bin}", "--out", "{scratch}/plan", "--root",
          "{root}", "{clock}"}},
        {"runner", {"{python}", "-I", kRunner, "{entry}", "{build}", "--out", "{scratch}/run", "--root", "{root}", "{clock}"}},
    };
    return t;
}

const std::vector<std::string>* templateOf(const std::string& id) {
    for (const auto& [k, v] : templates())
        if (k == id) return &v;
    return nullptr;
}

std::vector<std::string> fill(const std::string& id, const Values& values) {
    std::vector<std::string> argv;
    Values all = values;
    all.emplace_back("repo", run::nativeString(repo()));
    for (std::string part : *templateOf(id)) {
        if (part == "{words}" || part == "{options}" || part == "{build}" || part == "{clock}") {
            const std::string key = part.substr(1, part.size() - 2);
            for (const auto& [k, v] : values)
                if (k == key && std::holds_alternative<std::vector<std::string>>(v))
                    for (const auto& x : std::get<std::vector<std::string>>(v)) argv.push_back(x);
            continue;
        }
        for (const auto& [k, v] : all) {
            if (!std::holds_alternative<std::string>(v)) continue;
            const std::string token = "{" + k + "}", val = std::get<std::string>(v);
            for (std::size_t pos = 0; (pos = part.find(token, pos)) != std::string::npos; pos += val.size())
                part.replace(pos, token.size(), val);
        }
        argv.push_back(part);
    }
    return argv;
}

void keepBlob(const Session& s, const std::string& data) {
    if (keyShapedText(data)) return;  // MG-5348: the record keeps hash and size; keep_blob in studio.py decides alike
    const fs::path blob = s.dir / "blobs" / sha256(data);
    if (isFile(blob)) return;
    std::error_code ec;
    fs::create_directories(blob.parent_path(), ec);
    writeBytes(blob, data);
}

std::vector<std::pair<std::string, std::string>> scratchHashes(const fs::path& folder) {
    std::vector<std::string> rel = filesUnder(folder);
    std::sort(rel.begin(), rel.end(), [](const std::string& a, const std::string& b) { return sortParts(a) < sortParts(b); });
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& r : rel) out.emplace_back(r, fileSha(folder / pathFromUtf8(r)).asString());
    return out;
}

std::string programFor(const fs::path& bin, const std::string& wanted) {
    const std::vector<std::string> names = wanted.empty() ? std::vector<std::string>{"midigenesis_ws", "midigenesis_studio_core"}
                                                          : std::vector<std::string>{wanted};
    for (const auto& n : names)
        if (isFile(bin / exe(n))) return n;
    std::string joined;
    for (const auto& n : names) joined += (joined.empty() ? "" : " or ") + n;
    throw OpError("io", "op.io.no_binary", "no " + joined + " in the binary folder");
}

Child runChild(Session& s, const std::string& verb, const std::string& tmpl, const std::vector<std::string>& argvIn,
               const fs::path& bin, const std::optional<fs::path>& scratch) {
    const fs::path cwd = scratch ? *scratch : s.scratch;
    std::error_code ec;
    fs::create_directories(cwd, ec);
    const bool recording = !scratch && verb != "replay";
    if (recording) noteInputs(s, cwd);
    std::vector<std::string> recorded, argv;
    for (const auto& a : argvIn) recorded.push_back(s.anchor(a, bin));
    for (const auto& a : recorded) argv.push_back(s.expand(a, bin, scratch));
    const auto qt = qtBin(bin);
    const FileState before = filesIn(cwd);
    const Started st = startChild(argv, cwd, qt);
    if (!st.started)
        throw OpError("io", "op.io.no_binary",
                      "cannot start " + (st.missing.empty() ? baseName(argv.empty() ? std::string() : argv[0]) : st.missing) + ": " +
                          (mg::platform::kWindows ? "The system cannot find the file specified" : "No such file or directory"));
    const FileState after = filesIn(cwd);
    mg::Json files = mg::Json::array();
    for (const auto& [k, v] : after) {  // sorted(after): the posix paths in string order
        const auto b = before.find(k);
        if (b != before.end() && b->second == v) continue;
        mg::Json f = mg::Json::object();
        f["path"] = k;
        f["sha256"] = fileSha(cwd / pathFromUtf8(k));
        f["bytes"] = mg::Json(static_cast<std::int64_t>(v.first));
        files.push(f);
    }
    keepBlob(s, st.out);
    for (const auto& f : files.asArray()) keepBlob(s, readBytes(cwd / pathFromUtf8(f["path"].asString())).value_or(""));
    if (recording) {
        const mg::Json state = scratchState(s);
        mg::Json doc = mg::Json::object();
        doc["children"] = mg::Json(static_cast<std::int64_t>(state["children"].asInt() + 1));
        mg::Json hashes = mg::Json::object();
        for (const auto& [k, v] : scratchHashes(cwd)) hashes[k] = v;
        doc["files"] = hashes;
        writeText(s.dir / "scratch-state.json", dumps(doc, Form::Spaced));
    }
    const mg::Json doc = jsonOut(st.out).value_or(mg::Json::object());
    mg::Json resultSha;
    if (tmpl.rfind("runner", 0) == 0 && argv.size() > 1) {
        const auto it = std::find(argv.begin(), argv.end() - 1, "--out");
        if (it != argv.end() - 1) resultSha = fileSha(cwd / pathFromUtf8(*(it + 1)) / "result.json");
    }
    mg::Json settings = mg::Json::object();
    if (qt) settings["PATH+"] = s.anchor(*qt, bin);
    mg::Json argvJson = mg::Json::array();
    for (const auto& a : recorded) argvJson.push(mg::Json(a));
    mg::Json rec = mg::Json::object();
    rec["kind"] = "child";
    rec["verb"] = verb;
    rec["template"] = tmpl;
    rec["argv"] = argvJson;
    rec["cwd"] = s.anchor(run::nativeString(cwd), bin);
    rec["exit"] = st.exit ? mg::Json(static_cast<std::int64_t>(*st.exit)) : mg::Json();
    rec["stdout_sha256"] = sha256(st.out);
    rec["stdout_bytes"] = mg::Json(static_cast<std::int64_t>(st.out.size()));
    rec["stderr_sha256"] = sha256(st.err);
    rec["stderr_bytes"] = mg::Json(static_cast<std::int64_t>(st.err.size()));
    rec["env_sha256"] = sha256(canonical(settings));
    rec["files"] = files;
    rec["runner_result_sha256"] = resultSha;
    rec["envelope_revision"] = doc["revision"].isString() ? doc["revision"] : mg::Json();
    rec["envelope_content_hash"] = doc["content_hash"].isString() ? doc["content_hash"] : mg::Json();
    return {rec, st.out};
}

namespace {

std::string stripBytes(const std::string& s) {
    const char* ws = " \t\n\r\x0b\x0c";
    const auto b = s.find_first_not_of(ws);
    return b == std::string::npos ? std::string() : s.substr(b, s.find_last_not_of(ws) - b + 1);
}

mg::Json presetFor(const fs::path& bin) {
    const auto text = readBytes(repo() / "CMakePresets.json");
    const auto doc = text ? parseJson(*text) : std::nullopt;
    if (!doc || !doc->isObject()) return mg::Json();
    for (const auto& p : (*doc)["configurePresets"].isArray() ? (*doc)["configurePresets"].asArray() : mg::JsonArray{}) {
        if (!p["binaryDir"].isString() || p["binaryDir"].asString().empty()) continue;
        std::string d = p["binaryDir"].asString();
        const std::string token = "${sourceDir}", src = run::nativeString(repo());
        for (std::size_t pos = 0; (pos = d.find(token, pos)) != std::string::npos; pos += src.size()) d.replace(pos, token.size(), src);
        const fs::path dir = run::resolvePath(pathFromUtf8(d));
        for (fs::path b = bin;; b = b.parent_path()) {
            if (run::samePath(b, dir)) return p["name"];
            if (b == b.parent_path() || b.empty()) break;
        }
    }
    return mg::Json();
}

}  // namespace

std::pair<std::vector<mg::Json>, mg::Json> versionRecords(Session& s, const std::string& verb, const fs::path& bin,
                                                          const std::vector<std::string>& programs) {
    std::vector<mg::Json> recs;
    mg::Json build = mg::Json::object();
    for (const auto& p : programs) {
        Child c = runChild(s, verb, "version", fill("version", {{"bin", run::nativeString(bin)}, {"program", exe(p)}}), bin);
        recs.push_back(c.rec);
        const std::string stripped = stripBytes(c.out);
        const auto lines = splitLinesText(stripped);
        const mg::Json doc = jsonOut(lines.empty() ? std::string() : lines.back()).value_or(mg::Json::object());
        mg::Json commit, dirty;
        if (doc["sourceCommit"].isString() && !doc["sourceCommit"].asString().empty() && doc["sourceCommit"].asString() != "unknown") {
            const std::string sc = doc["sourceCommit"].asString();
            commit = sc;
            dirty = mg::Json(sc.size() >= 6 && sc.compare(sc.size() - 6, 6, "-dirty") == 0);
        }
        mg::Json b = mg::Json::object();
        b["version_sha256"] = c.rec["stdout_sha256"];
        b["source_commit"] = commit;
        b["source_dirty"] = dirty;
        b["build_type"] = doc["buildType"];
        b["compiler"] = doc["compiler"];
        b["preset"] = presetFor(bin);
        b["binary_sha256_info"] = fileSha(bin / exe(p));
        build[p] = b;
    }
    return {recs, build};
}

}  // namespace mgevidence::op
