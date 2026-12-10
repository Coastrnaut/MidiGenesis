// MG-972 (Round 7 HB): the MG-666 runner tests converted from Python (tests/r6/runner/test_<name>.py) to one C++
// program with one case per CTest. Subject: the experiment runner scripts/experiments/run_experiment.py (and the
// frozen-file writer freeze.py), both retained Python run as subprocesses (lead rule T4); the runner itself starts
// `mg_evidence run` and the studio CLIs. Planted roots are built here as tests/r6/runner/plant.py builds them (the
// fixture registry with computed Index hashes, claim-table rules, validated methods, the fixture analyses e90-e97 that
// stay Python fixtures, the fixture manifest, then `freeze.py --write`); expected values are the hand-written constants
// of the old tests, and hashes use the test-only sha256 of tests/harness (T1). Assertion ids: the assertion maps in
// specs/972-mg-972-convert-runner-process/evidence/.
//
//   mg_core_tests r6_runner_harness <case> --repo DIR --python EXE --git EXE [--midigenesis EXE --studio-core EXE]
//   cases: runner method_gate raw_p_only wrong_build bin_root claim_table_rules_frozen refuses_changed_hash null_report
//          failure_standins deviation_planted deviation_report unvalidated_method [--evidence FILE] (MG-1083b)
#include "files.h"
#include "json_canon.h"
#include "report.h"
#include "subprocess.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace fs = std::filesystem;
using mgh::JsonValue;

namespace {

struct Env {
    fs::path repo, python, git;
    std::string midigenesis, studio, standin;
};

std::string exeName(const std::string& n) {
#ifdef _WIN32
    return n + ".exe";
#else
    return n;
#endif
}

std::string lf(std::string s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') continue;
        out += s[i];
    }
    return out;
}

bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }
bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }
std::string tail(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }

std::string readOr(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::string();
    return mgh::readBytes(p);
}

JsonValue readJson(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return JsonValue{JsonValue::Kind::Object};
    return mgh::parseJson(mgh::readBytes(p));
}

// Python's dict.get on nested objects: nullptr when any step is absent or not an object.
const JsonValue* at(const JsonValue& v, std::initializer_list<const char*> keys) {
    const JsonValue* cur = &v;
    for (const char* k : keys) {
        if (cur->kind != JsonValue::Kind::Object) return nullptr;
        cur = cur->find(k);
        if (!cur) return nullptr;
    }
    return cur;
}
std::string str(const JsonValue& v, std::initializer_list<const char*> keys) {
    const JsonValue* x = at(v, keys);
    return x && x->kind == JsonValue::Kind::String ? x->text : std::string();
}
bool has(const JsonValue& v, const char* key) { return v.kind == JsonValue::Kind::Object && v.find(key); }
bool isStr(const JsonValue* x, const std::string& s) { return x && x->kind == JsonValue::Kind::String && x->text == s; }
bool isTrue(const JsonValue* x) { return x && x->kind == JsonValue::Kind::Bool && x->boolean; }
bool isFalse(const JsonValue* x) { return x && x->kind == JsonValue::Kind::Bool && !x->boolean; }
bool isNull(const JsonValue* x) { return !x || x->kind == JsonValue::Kind::Null; }
bool isInt(const JsonValue* x, long long n) {
    return x && x->kind == JsonValue::Kind::Number && x->text.find_first_of(".eE") == std::string::npos &&
           std::stoll(x->text) == n;
}
bool isFloat(const JsonValue* x) {
    return x && x->kind == JsonValue::Kind::Number && x->text.find_first_of(".eE") != std::string::npos;
}
// Python truthiness of a value from dict.get (absent counts as None).
bool truthy(const JsonValue* x) {
    if (!x) return false;
    switch (x->kind) {
        case JsonValue::Kind::Null: return false;
        case JsonValue::Kind::Bool: return x->boolean;
        case JsonValue::Kind::Number: return std::stod(x->text) != 0.0;
        case JsonValue::Kind::String: return !x->text.empty();
        case JsonValue::Kind::Array: return !x->items.empty();
        case JsonValue::Kind::Object: return !x->members.empty();
    }
    return false;
}
std::string canon(const JsonValue* x) { return x ? mgh::canonical(*x) : std::string("(missing)"); }
JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}

std::vector<JsonValue> jsonLines(const std::string& text) {
    std::vector<JsonValue> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        out.push_back(mgh::parseJson(line));
    }
    return out;
}

// ---- entry hashes (test-only: the Index hash is the sha256 of the text from `## Exx` up to the next `## ` line) ----
std::map<std::string, std::string> entryTexts(const std::string& text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (true) {
        const std::size_t nl = text.find('\n', start);
        lines.push_back(text.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    static const std::regex head(R"(^## (E[0-9]+)\s*$)");
    std::map<std::string, std::string> out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch m;
        if (!std::regex_match(lines[i], m, head)) continue;
        std::size_t j = i + 1;
        while (j < lines.size() && !startsWith(lines[j], "## ")) ++j;
        std::string body;
        for (std::size_t k = i; k < j; ++k) body += (k > i ? "\n" : "") + lines[k];
        while (!body.empty() && body.back() == '\n') body.pop_back();
        out[m[1].str()] = body;
    }
    return out;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

// Removes a tree with read-only files (git objects), as tests/r6/runner/tmpclean.py does.
void removeTree(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) return;
    for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        std::error_code e2;
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, e2);
    }
    fs::remove_all(p, ec);
}

fs::path freshTemp(const std::string& prefix) {
    std::random_device rd;
    std::mt19937_64 gen((static_cast<unsigned long long>(rd()) << 32) ^ rd());
    const fs::path base = fs::temp_directory_path();
    for (int i = 0; i < 100; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%08llx", static_cast<unsigned long long>(gen() & 0xffffffffULL));
        const fs::path p = base / (prefix + buf);
        std::error_code ec;
        if (fs::create_directory(p, ec)) return p;
    }
    throw std::runtime_error("cannot create a temporary folder");
}

mgh::RunResult runProc(const std::string& program, std::vector<std::string> args, const fs::path& cwd = {},
                       std::vector<std::pair<std::string, std::string>> env = {}, double timeout = 600.0) {
    mgh::RunSpec s;
    s.program = program;
    s.args = std::move(args);
    s.workingDir = cwd.empty() ? std::string() : cwd.string();
    s.env = std::move(env);
    s.timeoutSeconds = timeout;
    return mgh::run(s);
}

JsonValue versionJson(const fs::path& exe) {
    const auto r = runProc(exe.string(), {"--version", "--json"}, {}, {}, 60.0);
    std::string last;
    std::istringstream in(r.out);
    std::string line;
    while (std::getline(in, line)) {
        if (line.find_first_not_of(" \t\r") != std::string::npos) last = line;
    }
    return mgh::parseJson(last);
}

const char* const kValidated =
    "{\n  \"methods\": {\n    \"percentile_bootstrap_ci\": {\n      \"evidence\": \"planted\",\n      \"status\": "
    "\"validated\"\n    },\n    \"sign_test\": {\n      \"evidence\": \"planted\",\n      \"status\": \"validated\"\n"
    "    },\n    \"wilcoxon_signed_rank_exact\": {\n      \"evidence\": \"planted\",\n      \"status\": "
    "\"validated\"\n    }\n  },\n  \"schema\": \"midigenesis.r6.validated_methods.v1\"\n}\n";

struct PlantOpts {
    bool bins = false;
    bool evidence = false;
    bool git = false;
    bool validated = true;
    bool rules = true;
    std::vector<std::pair<std::string, std::string>> overrides;  // record key (or release.<key>) -> JSON text
    // MG-1083b: an edit of the fixture registry text before the Index hashes (test_unvalidated_method.py fixtures())
    std::function<std::string(std::string)> editEntries;
};

// A planted root under a fresh temporary folder (tests/r6/runner/plant.py Planted).
class Planted {
public:
    fs::path tmp, root, binRoot;

    Planted(const Env& env, const PlantOpts& o) : env_(env) {
        tmp = freshTemp("mg666-");
        root = tmp / "root";
        binRoot = tmp / "bin";
        const fs::path fix = env.repo / "tests/r6/runner/fixtures";
        std::string text = lf(mgh::readBytes(fix / "entries.md"));
        if (o.editEntries) text = o.editEntries(text);
        for (const auto& [eid, body] : entryTexts(text)) text = replaceAll(text, "{" + eid + "}", mgh::sha256Hex(body));
        mgh::writeBytes(root / "docs/lab/round6/experiments-r6.md", text);
        if (o.rules) {
            copy(env.repo / "docs/lab/engineering/rounds/round6/claim-table-rules.md",
                 root / "docs/lab/engineering/rounds/round6/claim-table-rules.md");
        }
        if (o.validated) mgh::writeBytes(root / "scripts/experiments/validated_methods.json", kValidated);
        for (const auto& e : fs::directory_iterator(fix / "analyses")) {
            const std::string name = e.path().filename().string();
            if (name.size() < 4 || name[0] != 'e' || e.path().extension() != ".py") continue;
            const fs::path d = root / "scripts/experiments" / e.path().stem();
            copy(e.path(), d / "analysis.py");
            copy(fix / "analyses/_common.py", d / "_common.py");
        }
        copy(env.repo / "tests/fixtures/r6/manifest.json", root / "tests/fixtures/r6/manifest.json");
        copy(env.repo / "tests/fixtures/mgl/valid/reference_plan.json", root / "song.json");
        const auto fr = python({(env.repo / "scripts/experiments/freeze.py").string(), "--write", "--root", root.string()});
        if (fr.exitCode != 0) throw std::runtime_error("planted freeze failed: " + fr.out + fr.err);
        if (o.bins && !env.midigenesis.empty() && !env.studio.empty()) {
            copy(env.midigenesis, binRoot / "release" / exeName("midigenesis"));
            copy(env.studio, binRoot / "release" / exeName("midigenesis_studio_core"));
            // MG-769 amendment 001 (FZ-01 F2/F3): the frozen folder holds the evidence tool and its poller too
            for (const char* tool : {"mg_evidence", "mg_evidence_poll", "mg_repo_check"}) {
                const fs::path built = fs::path(env.studio).parent_path() / exeName(tool);
                std::error_code ec;
                if (fs::is_regular_file(built, ec)) copy(built, binRoot / "release" / exeName(tool));
            }
        }
        if (o.evidence) {
            const JsonValue v = versionJson(binRoot / "release" / exeName("midigenesis"));
            const JsonValue fm = readJson(env.repo / "tests/fixtures/r6/manifest.json");
            auto field = [&](const char* k) { const JsonValue* x = v.find(k); return x ? *x : JsonValue{}; };
            JsonValue rel{JsonValue::Kind::Object};
            rel.members["preset"] = jstr("windows-msvc-release");
            rel.members["build_type"] = field("buildType");
            rel.members["fp_mode"] = field("fpMode");
            rel.members["qt"] = field("qt");
            rel.members["compiler"] = field("compiler");
            rel.members["engine_version"] = field("engineVersion");
            rel.members["clis"] = mgh::parseJson(R"(["midigenesis","midigenesis_studio_core"])");
            JsonValue rec{JsonValue::Kind::Object};
            rec.members["schema"] = jstr("midigenesis.r6.evidence_build.v1");
            rec.members["source_commit"] = field("sourceCommit");
            rec.members["bin_root"] = jstr(binRoot.generic_string());
            const JsonValue* set = fm.find("set_sha256");
            rec.members["fixture_set_sha256"] = set ? *set : JsonValue{};
            for (const auto& [k, val] : o.overrides) {
                if (startsWith(k, "release.")) rel.members[k.substr(8)] = mgh::parseJson(val);
                else rec.members[k] = mgh::parseJson(val);
            }
            rec.members["configurations"].kind = JsonValue::Kind::Object;
            rec.members["configurations"].members["release"] = rel;
            mgh::writeBytes(root / "docs/lab/engineering/rounds/round6/evidence-build.json", mgh::canonical(rec) + "\n");
        }
        if (o.git) commit();
    }
    ~Planted() { removeTree(tmp); }
    Planted(const Planted&) = delete;
    Planted& operator=(const Planted&) = delete;

    mgh::RunResult python(std::vector<std::string> args, const fs::path& cwd = {},
                          std::vector<std::pair<std::string, std::string>> extraEnv = {}) const {
        args.insert(args.begin(), "-I");
        return runProc(env_.python.string(), std::move(args), cwd.empty() ? tmp : cwd, std::move(extraEnv));
    }
    mgh::RunResult git(std::vector<std::string> args) const {
        std::vector<std::string> a = {"-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c",
                                      "core.autocrlf=false", "-c", "commit.gpgsign=false", "-C", root.string()};
        a.insert(a.end(), args.begin(), args.end());
        return runProc(env_.git.string(), a, {},
                       {{"GIT_AUTHOR_DATE", "2026-12-01T00:00:00Z"}, {"GIT_COMMITTER_DATE", "2026-12-01T00:00:00Z"}},
                       120.0);
    }
    void commit() const {
        std::error_code ec;
        if (!fs::is_directory(root / ".git", ec)) {
            git({"init", "-q"});
            mgh::writeBytes(root / ".gitignore", "out/\n__pycache__/\n");
        }
        git({"add", "-A"});
        git({"commit", "-q", "-m", "planted"});
    }
    // The repository's runner on this root (plant.py Planted.run).
    mgh::RunResult run(std::vector<std::string> args, const fs::path& cwd = {},
                       std::vector<std::pair<std::string, std::string>> extraEnv = {}) const {
        args.insert(args.begin(), (env_.repo / "scripts/experiments/run_experiment.py").string());
        args.push_back("--root");
        args.push_back(root.string());
        return python(std::move(args), cwd, std::move(extraEnv));
    }
    // `mg_evidence run` on this root directly (built beside midigenesis_studio_core), with the repository's runner as
    // the analysis-step host; empty exit -1 result when --studio-core was not given or mg_evidence is absent.
    mgh::RunResult evidenceRun(std::vector<std::string> args) const {
        // a registered run (--bin-root) starts the frozen folder's copy (MG-769 amendment 001, FZ-01 F3)
        const bool registered = std::find(args.begin(), args.end(), "--bin-root") != args.end();
        std::error_code ec;
        const fs::path frozen = binRoot / "release" / exeName("mg_evidence");
        const fs::path tool = registered && fs::is_regular_file(frozen, ec)
                                  ? frozen : fs::path(env_.studio).parent_path() / exeName("mg_evidence");
        if (env_.studio.empty() || !fs::is_regular_file(tool, ec)) return mgh::RunResult{};
        args.insert(args.begin(), "run");
        for (const std::string& v : {std::string("--root"), root.string(), std::string("--python"), env_.python.string(),
                                     std::string("--runner"), (env_.repo / "scripts/experiments/run_experiment.py").string()})
            args.push_back(v);
        return runProc(tool.string(), std::move(args), tmp);
    }
    fs::path dryDir(const std::string& eid) const { return root / "out/r6-dry" / ("E-" + eid.substr(1)); }
    fs::path resultDir(const std::string& eid) const {
        return root / "docs/lab/engineering/rounds/round6/results" / ("E-" + eid.substr(1));
    }

private:
    static void copy(const fs::path& from, const fs::path& to) {
        fs::create_directories(to.parent_path());
        fs::copy_file(from, to, fs::copy_options::overwrite_existing);
    }
    Env env_;
};

std::string rc(const mgh::RunResult& r) { return "exit " + std::to_string(r.exitCode); }

// ---- governance.r6_runner ----------------------------------------------------------------------------------------
std::vector<std::string> csvRow(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool q = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (q) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (c == '"') q = false;
            else cur += c;
        } else if (c == '"') q = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    out.push_back(cur);
    return out;
}

void checkSongs(mgh::Report& rep, const Planted& pl, const JsonValue& man, const std::string& run) {
    const fs::path songs = pl.root / "out/experiments/E-93" / run / "songs";
    const fs::path mid = songs / "release" / "reference_plan_s7.mid";
    const std::string bytes = readOr(mid);
    if (!rep.check(bytes.substr(0, 4) == "MThd", "RN-018", run + ": song not kept as a standard MIDI file: " + mid.string()))
        return;
    rep.check(fs::is_regular_file(songs / "release" / "reference_plan_s7.plan.json"), "RN-019",
              run + ": plan source not kept beside the song");
    const fs::path index = songs / "index.csv";
    const std::string idx = readOr(index);
    std::istringstream in(idx);
    std::string line;
    std::vector<std::string> header;
    std::vector<std::map<std::string, std::string>> rows;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (header.empty()) { header = csvRow(line); continue; }
        if (line.empty()) continue;
        const auto cells = csvRow(line);
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < header.size() && i < cells.size(); ++i) row[header[i]] = cells[i];
        rows.push_back(row);
    }
    const std::map<std::string, std::string> want = {
        {"file", "release/reference_plan_s7.mid"}, {"kind", "midi"}, {"experiment", "E93"}, {"arm", "release"},
        {"unit", "reference_plan"}, {"seed", "7"}, {"sha256", mgh::sha256Hex(bytes)}};
    bool listed = false;
    for (const auto& row : rows) {
        bool all = true;
        for (const auto& [k, v] : want) {
            auto it = row.find(k);
            if (it == row.end() || it->second != v) all = false;
        }
        listed = listed || all;
    }
    rep.check(listed, "RN-020", run + ": index.csv does not list the song with its sha256: " + idx);
    bool cmd = true;
    for (const auto& row : rows) {
        auto it = row.find("command");
        if (it == row.end() || !startsWith(it->second, "midigenesis_studio_core studio snapshot")) cmd = false;
    }
    rep.check(cmd, "RN-021", run + ": index.csv command column: " + idx);
    const JsonValue* rec = man.find("songs");
    JsonValue want2{JsonValue::Kind::Object};
    want2.members["folder"] = jstr("out/experiments/E-93/" + run + "/songs");
    want2.members["count"] = mgh::parseJson("1");
    want2.members["index_sha256"] = jstr(mgh::sha256Hex(idx));
    rep.check(rec && !mgh::firstDifference(*rec, want2), "RN-022", run + ": manifest songs block: " + canon(rec));
}

void checkErrorMode(mgh::Report& rep, const Env& env) {
#ifdef _WIN32
    // Each harness module turns off system error dialogs for itself and its children: a child started with the
    // default error mode imports the module and starts a grandchild that reports GetErrorMode. The probe runs with
    // this process's error mode cleared, as CREATE_DEFAULT_ERROR_MODE gave the old Python child.
    const UINT saved = GetErrorMode();
    SetErrorMode(0);
    const std::string probe = "import ctypes; print(ctypes.windll.kernel32.GetErrorMode())";
    std::string scripts = (env.repo / "scripts" / "experiments").string();
    for (const char* mod : {"json", "freeze", "run_experiment", "evidence", "studio", "corpus"}) {
        const std::string code = "import subprocess, sys; sys.path.insert(0, r'" + scripts + "'); import " + mod +
                                 "; r = subprocess.run([sys.executable, '-I', '-c', '" + probe +
                                 "'], capture_output=True, text=True); print(r.stdout.strip())";
        const auto r = runProc(env.python.string(), {"-I", "-c", code}, {}, {}, 120.0);
        long long mode = -1;
        std::istringstream in(r.out);
        std::string w, last;
        while (in >> w) last = w;
        if (r.exitCode == 0 && !last.empty()) {
            try { mode = std::stoll(last); } catch (...) { mode = -1; }
        }
        const bool set = mode >= 0 && (mode & 0x8003) == 0x8003;
        const bool wantSet = std::string(mod) != "json";
        rep.check(mode >= 0 && set == wantSet, "RN-001",
                  std::string(mod) + ": a grandchild's error mode is " + std::to_string(mode) + " (want 0x8003 " +
                      (wantSet ? "set" : "clear") + "): " + tail(r.err, 300));
    }
    SetErrorMode(saved);
#else
    (void)rep;
    (void)env;
#endif
}

std::set<std::string> homeVariants() {
#ifdef _WIN32
    const char* h = std::getenv("USERPROFILE");
#else
    const char* h = std::getenv("HOME");
#endif
    std::string home = h ? h : "";
    auto lower = [](std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; };
    const std::string fwd = replaceAll(home, "\\", "/");
    return {home, fwd, replaceAll(home, "\\", "\\\\"), lower(home), lower(fwd)};
}

int caseRunner(const Env& env) {
    mgh::Report rep("r6_runner");
    const std::string dev = fs::absolute(env.studio).parent_path().string();
    checkErrorMode(rep, env);
    Planted pl(env, {});
    const fs::path ev = pl.tmp / "evidence";
    const fs::path other = pl.tmp / "elsewhere";
    fs::create_directories(other);
    auto r = pl.run({"E93", "--dev-bin", dev, "--evidence-dir", ev.string(), "--clock", "2026-12-04T00:00:00Z"}, other);
    const fs::path d = pl.dryDir("E93");
    if (!rep.check(r.exitCode == 0 && contains(r.out, "outcome: support"), "RN-002",
                   "E93 dry run: " + rc(r) + " " + r.out + " " + r.err))
        return rep.finish();
    JsonValue man = readJson(d / "manifest.json");
    static const char* const fields[] = {
        "entry", "entry_sha256", "mode", "runner_version", "scripts_r6_sha256", "driving_commit", "driving_clean",
        "evidence_source_commit", "preset", "compiler", "compiler_flags", "build_type", "qt", "engine_version",
        "configurations", "binary_sha256", "seeds", "fixture_set_sha256", "fixture_manifest_sha256", "weight",
        "family", "moves", "methods", "fallback", "support_rule", "method_gate", "claim_table_rules_sha256",
        "checks", "started_utc", "ended_utc", "outcome", "exit_code", "reuse_key"};
    for (const char* k : fields) rep.check(has(man, k), "RN-003", std::string("manifest field missing: ") + k);
    for (const char* k : {"entry_sha256", "compiler", "engine_version", "fixture_set_sha256", "fixture_manifest_sha256",
                          "scripts_r6_sha256", "runner_version", "started_utc", "ended_utc"})
        rep.check(truthy(man.find(k)), "RN-004", std::string("manifest field empty: ") + k);
    rep.check(isStr(man.find("mode"), "dry") && isFalse(man.find("of_record")), "RN-005", "dry run not marked dry / not of record");
    std::string seeds = "[";
    for (int s = 20261203; s < 20261213; ++s) seeds += (s > 20261203 ? "," : "") + std::to_string(s);
    seeds += "]";
    rep.check(canon(man.find("seeds")) == seeds, "RN-006", "seeds not the fixture manifest run seeds: " + canon(man.find("seeds")));
    const std::string fp = str(man, {"compiler_flags", "fp"});
    rep.check(fp == "precise" || fp == "fast" || fp == "strict", "RN-007", "compiler flags: " + canon(man.find("compiler_flags")));
    const JsonValue* sc = at(man, {"configurations", "release", "clis", "midigenesis_studio_core"});
    rep.check(sc && truthy(sc->find("binary_sha256_informational")), "RN-008", "binary sha256 (informational) not recorded");
    rep.check(contains(str(man, {"binary_sha256"}), "informational"), "RN-009", "binary sha256 not marked informational");
    const auto lines = jsonLines(readOr(d / "attempts.jsonl"));
    std::vector<const JsonValue*> calls;
    bool anyCheck = false;
    for (const auto& x : lines) {
        if (isStr(x.find("kind"), "call")) calls.push_back(&x);
        if (isStr(x.find("kind"), "check")) anyCheck = true;
    }
    bool callsOk = calls.size() == 2;
    for (const auto* c : calls) callsOk = callsOk && isInt(c->find("exit"), 0) && isTrue(c->find("ok"));
    std::string callText;
    for (const auto* c : calls) callText += mgh::canonical(*c) + " ";
    rep.check(callsOk, "RN-010", "attempt log calls: " + callText);
    bool viaStudio = true;
    for (const auto* c : calls) viaStudio = viaStudio && isStr(c->find("program"), "midigenesis_studio_core");
    rep.check(viaStudio, "RN-011", "a call did not go through the studio CLI");
    rep.check(anyCheck, "RN-012", "attempt log has no check lines");
    rep.check(contains(readOr(d / "deviations.md"), "none"), "RN-013", "deviations.md does not state none");
    const JsonValue res = readJson(d / "result.json");
    rep.check(isStr(res.find("outcome"), "support") && contains(readOr(d / "result.md"), "Outcome: support"), "RN-014",
              "result: " + mgh::canonical(res));
    const JsonValue rr = readJson(ev / "runner-run.json");
    const JsonValue* files = rr.find("files_sha256");
    if (files && files->kind == JsonValue::Kind::Object) {
        for (const auto& [name, sha] : files->members)
            rep.check(mgh::sha256Hex(readOr(ev / name)) == sha.text, "RN-015", "evidence copy sha256 mismatch: " + name);
    }
    rep.check(isInt(rr.find("exit_code"), 0) && files && files->members.size() == 5, "RN-016", "runner-run.json: " + mgh::canonical(rr));
    const auto hv = homeVariants();
    for (const fs::path& folder : {d, ev}) {
        std::error_code ec;
        for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec)) {
            if (!it->is_regular_file()) continue;
            const std::string t = mgh::readBytes(it->path());
            bool found = false;
            for (const auto& h : hv) found = found || (!h.empty() && contains(t, h));
            rep.check(!found, "RN-017", "home-directory path in " + it->path().filename().string());
        }
    }
    checkSongs(rep, pl, man, "20261204T000000Z");
    r = pl.run({"E93", "--dev-bin", dev, "--clock", "2026-12-04T00:00:00Z"}, other);
    checkSongs(rep, pl, readJson(d / "manifest.json"), "20261204T000000Z-2");
    rep.check(fs::is_regular_file(pl.root / "out/experiments/E-93/20261204T000000Z/songs/release/reference_plan_s7.mid"),
              "RN-023", "the second run removed the first run's song");
    fs::remove(pl.root / "tests/fixtures/r6/manifest.json");
    r = pl.run({"E93", "--dev-bin", dev});
    man = readJson(d / "manifest.json");
    const JsonValue* fx = nullptr;
    if (const JsonValue* checks = man.find("checks")) {
        for (const auto& c : checks->items) {
            if (isStr(c.find("step"), "fixture_manifest")) { fx = &c; break; }
        }
    }
    rep.check(r.exitCode == 0 && isNull(man.find("fixture_set_sha256")) && fx && contains(str(*fx, {"detail"}), "missing"),
              "RN-024", "missing fixture manifest not recorded as null: " + canon(man.find("fixture_set_sha256")) + " " + canon(fx));
    return rep.finish();
}

// ---- governance.r6_runner_method_gate ----------------------------------------------------------------------------
int caseMethodGate(const Env& env) {
    mgh::Report rep("r6_runner_method_gate");
    const std::string dev = fs::absolute(env.studio).parent_path().string();
    Planted pl(env, {});
    const fs::path d = pl.dryDir("E92");
    auto r = pl.run({"E92", "--dry-run"});
    JsonValue res = readJson(d / "result.json");
    rep.check(r.exitCode == 7 && isStr(res.find("reason"), "method_not_validated: unvalidated_test") && !has(res, "primary"),
              "MGT-001", "absent method: " + rc(r) + " " + mgh::canonical(res));
    rep.check(!contains(readOr(d / "deviations.md"), "fallback analysis used"), "MGT-002", "analysis ran despite the refusal");
    r = pl.run({"E92", "--dry-run", "--use-fallback"});
    res = readJson(d / "result.json");
    const JsonValue man = readJson(d / "manifest.json");
    const std::string devMd = readOr(d / "deviations.md");
    rep.check(r.exitCode == 0 && isStr(res.find("outcome"), "support") && isStr(man.find("fallback_used"), "sign_test"),
              "MGT-003", "fallback run: " + rc(r) + " " + canon(res.find("outcome")) + " " + canon(man.find("fallback_used")));
    rep.check(contains(devMd, "unvalidated_test refused") && contains(devMd, "fallback sign_test used"), "MGT-004",
              "fallback deviation not logged: " + devMd);
    rep.check(canon(man.find("methods_refused")) == R"(["unvalidated_test"])" && isStr(man.find("method_gate"), "checked"),
              "MGT-005", "manifest method gate: " + canon(man.find("method_gate")) + " " + canon(man.find("methods_refused")));
    const fs::path vm = pl.root / "scripts/experiments/validated_methods.json";
    JsonValue doc = readJson(vm);
    doc.members["methods"].members["sign_test"].members["status"] = jstr("failed");
    mgh::writeBytes(vm, mgh::canonical(doc));
    r = pl.run({"E92", "--dry-run", "--use-fallback"});
    rep.check(r.exitCode == 7 && contains(r.out, "method_not_validated"), "MGT-006", "unvalidated fallback accepted: " + rc(r) + " " + r.out);
    doc.members["methods"].members["wilcoxon_signed_rank_exact"].members["status"] = jstr("failed");
    mgh::writeBytes(vm, mgh::canonical(doc));
    r = pl.run({"E94", "--dry-run"});
    res = readJson(pl.dryDir("E94") / "result.json");
    rep.check(r.exitCode == 7 && isStr(res.find("reason"), "method_not_validated: wilcoxon_signed_rank_exact"), "MGT-007",
              "failed method: " + rc(r) + " " + mgh::canonical(res));
    fs::remove(vm);
    r = pl.run({"E94", "--dry-run"});
    res = readJson(pl.dryDir("E94") / "result.json");
    rep.check(r.exitCode == 7 && contains(str(res, {"reason"}), "wilcoxon_signed_rank_exact"), "MGT-008",
              "missing validated list: " + rc(r) + " " + mgh::canonical(res));
    r = pl.run({"E93", "--dev-bin", dev});
    const JsonValue m93 = readJson(pl.dryDir("E93") / "manifest.json");
    rep.check(r.exitCode == 0 && isStr(m93.find("method_gate"), "skipped"), "MGT-009",
              "census did not skip the gate: " + rc(r) + " " + canon(m93.find("method_gate")));
    return rep.finish();
}

// ---- governance.r6_runner_raw_p_only -----------------------------------------------------------------------------
void keysOf(const JsonValue& o, std::vector<std::string>& out) {
    if (o.kind == JsonValue::Kind::Object) {
        for (const auto& [k, v] : o.members) {
            out.push_back(k);
            keysOf(v, out);
        }
    } else if (o.kind == JsonValue::Kind::Array) {
        for (const auto& v : o.items) keysOf(v, out);
    }
}

std::string codeOnly(const std::string& text) {
    std::string out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out += line.substr(0, line.find('#')) + "\n";
    }
    return out;
}

int caseRawPOnly(const Env& env) {
    mgh::Report rep("r6_runner_raw_p_only");
    const std::regex adj("holm|adjust", std::regex::icase);
    {
        Planted pl(env, {});
        auto r = pl.run({"E94", "--dry-run"});
        JsonValue res = readJson(pl.dryDir("E94") / "result.json");
        const JsonValue* p = res.find("primary");
        rep.check(r.exitCode == 0 && isStr(res.find("outcome"), "support"), "RP-001", "E94: " + rc(r) + " " + canon(res.find("outcome")));
        const JsonValue* praw = p ? p->find("p_raw") : nullptr;
        rep.check(isFloat(praw) && std::stod(praw->text) < 0.05 && p && isTrue(p->find("support_predicate_raw")), "RP-002",
                  "E94 raw p / raw predicate: " + canon(praw) + " " + canon(p ? p->find("support_predicate_raw") : nullptr));
        std::vector<std::string> ks;
        keysOf(res, ks);
        std::string bad;
        for (const auto& k : ks) if (std::regex_search(k, adj)) bad += k + " ";
        rep.check(bad.empty(), "RP-003", "adjusted keys in the result: " + bad);
        r = pl.run({"E95", "--dry-run"});
        res = readJson(pl.dryDir("E95") / "result.json");
        rep.check(r.exitCode == 5 && isStr(res.find("outcome"), "not_run") && contains(str(res, {"reason"}), "primary.holm_p"),
                  "RP-004", "E95 Holm p accepted: " + rc(r) + " " + mgh::canonical(res));
        ks.clear();
        keysOf(res, ks);
        bool any = false;
        for (const auto& k : ks) any = any || std::regex_search(k, adj);
        rep.check(!any, "RP-005", "E95 rejected result still carries an adjusted key");
    }
    const std::regex holmCall(R"(\bholm\s*\()");
    const std::string fz = codeOnly(mgh::readBytes(env.repo / "scripts/experiments/freeze.py"));
    std::set<std::string> used;
    const std::regex statsUse(R"(\bstats\.(\w+))");
    for (auto it = std::sregex_iterator(fz.begin(), fz.end(), statsUse); it != std::sregex_iterator(); ++it)
        used.insert((*it)[1].str());
    bool beyond = false;
    std::string usedText;
    for (const auto& u : used) {
        usedText += u + " ";
        if (u != "size_entry" && u != "freeze_problem") beyond = true;
    }
    rep.check(!std::regex_search(fz, holmCall) && !std::regex_search(fz, std::regex(R"(from\s+stats)")) && !beyond, "RP-006",
              "freeze.py calls Holm or uses the statistics package beyond the power gate: " + usedText);
    const std::string rx = codeOnly(mgh::readBytes(env.repo / "scripts/experiments/run_experiment.py"));
    rep.check(!std::regex_search(rx, holmCall) && !std::regex_search(rx, std::regex(R"(import\s+stats|from\s+stats)")),
              "RP-007", "run_experiment.py calls Holm or imports the statistics package");
    return rep.finish();
}

// ---- governance.r6_runner_wrong_build ----------------------------------------------------------------------------
void refusedWrongBuild(mgh::Report& rep, const Planted& pl, const std::string& label, const std::string& needle) {
    const auto r = pl.run({"E93", "--bin-root", pl.binRoot.string()});
    const fs::path d = pl.resultDir("E93");
    const JsonValue res = readJson(d / "result.json");
    std::string reason = str(res, {"reason"});
    // MG-769 amendment 001 (FZ-01 F2): the wrapper refuses a missing frozen mg_evidence before anything starts, so
    // that refusal writes no result.json; its reason is the stderr line `error: refused: <reason>`
    if (reason.empty()) {
        const std::string mark = "error: refused: ";
        const auto at = r.err.find(mark);
        if (at != std::string::npos) {
            reason = r.err.substr(at + mark.size());
            reason = reason.substr(0, reason.find_first_of("\r\n"));
        }
    }
    if (!rep.check(r.exitCode == 7 && startsWith(reason, "wrong_build") && contains(reason, needle), "WB-001",
                   label + ": " + rc(r) + " " + reason + " " + tail(r.err, 300)))
        return;
    bool ran = has(res, "primary");
    for (const auto& x : jsonLines(readOr(d / "attempts.jsonl"))) ran = ran || isStr(x.find("kind"), "call");
    rep.check(!ran, "WB-002", label + ": the analysis ran on a wrong build");
}

PlantOpts binsOpts(bool evidence, bool git, std::vector<std::pair<std::string, std::string>> over = {}) {
    PlantOpts o;
    o.bins = true;
    o.evidence = evidence;
    o.git = git;
    o.overrides = std::move(over);
    return o;
}

int caseWrongBuild(const Env& env) {
    mgh::Report rep("r6_runner_wrong_build");
    { Planted pl(env, binsOpts(true, true, {{"source_commit", "\"" + std::string(40, '0') + "\""}}));
      refusedWrongBuild(rep, pl, "other source commit", "source_commit"); }
    { Planted pl(env, binsOpts(false, true));
      refusedWrongBuild(rep, pl, "missing record", "evidence-build.json missing"); }
    { Planted pl(env, binsOpts(true, true, {{"release.clis", R"(["midigenesis","midigenesis_studio_core","midigenesis_ws"])"}}));
      refusedWrongBuild(rep, pl, "missing CLI", "midigenesis_ws missing"); }
    { Planted pl(env, binsOpts(true, true));
      removeTree(pl.binRoot / "release");
      fs::create_directories(pl.binRoot / "core-release");
      // MG-769 amendment 001 (FZ-01 F2): without the release folder the frozen mg_evidence is missing, refused first
      refusedWrongBuild(rep, pl, "missing configuration folder", "a registered run takes only the frozen"); }
    { Planted pl(env, binsOpts(true, false));
      const fs::path recp = pl.root / "docs/lab/engineering/rounds/round6/evidence-build.json";
      JsonValue doc = readJson(recp);
      JsonValue cfg{JsonValue::Kind::Object};
      cfg.members["core-release"] = doc.members["configurations"].members["release"];
      doc.members["configurations"] = cfg;
      mgh::writeBytes(recp, mgh::canonical(doc));
      pl.commit();
      refusedWrongBuild(rep, pl, "configuration not in the record", "configuration release not in the evidence-build record"); }
    return rep.finish();
}

// ---- governance.r6_runner_bin_root -------------------------------------------------------------------------------
int caseBinRoot(const Env& env) {
    mgh::Report rep("r6_runner_bin_root");
    auto run = [](const Planted& pl, JsonValue& res) {
        auto r = pl.run({"E93", "--bin-root", pl.binRoot.string()});
        res = readJson(pl.resultDir("E93") / "result.json");
        return r;
    };
    {
        Planted pl(env, binsOpts(true, true));
        JsonValue res;
        const auto r = run(pl, res);
        const fs::path d = pl.resultDir("E93");
        if (rep.check(r.exitCode == 0 && isStr(res.find("outcome"), "support") && isStr(res.find("mode"), "registered"),
                      "BR-001", "matching tree: " + rc(r) + " " + mgh::canonical(res) + " " + tail(r.err, 400))) {
            const JsonValue man = readJson(d / "manifest.json");
            const JsonValue v = versionJson(pl.binRoot / "release" / exeName("midigenesis"));
            const JsonValue* cli = at(man, {"configurations", "release", "clis"});
            rep.check(str(man, {"evidence_source_commit"}) == str(v, {"sourceCommit"}) && isTrue(man.find("of_record")),
                      "BR-002", "manifest evidence commit / of record: " + canon(man.find("evidence_source_commit")));
            const JsonValue* mv = cli ? at(*cli, {"midigenesis", "version_json"}) : nullptr;
            const JsonValue* ms = cli ? at(*cli, {"midigenesis", "binary_sha256_informational"}) : nullptr;
            rep.check(mv && !mgh::firstDifference(*mv, v) && truthy(ms), "BR-003",
                      "manifest lacks the CLI version JSON or the informational binary sha256");
            rep.check(str(man, {"compiler"}) == str(v, {"compiler"}) && isStr(man.find("preset"), "windows-msvc-release"),
                      "BR-004", "manifest compiler/preset: " + canon(man.find("compiler")) + " " + canon(man.find("preset")));
            rep.check(truthy(man.find("driving_clean")) && truthy(man.find("driving_commit")), "BR-005",
                      "manifest driving tree not recorded clean");
            std::map<std::string, std::string> before;
            for (const char* n : {"result.json", "manifest.json", "attempts.jsonl"}) before[n] = readOr(d / n);
            pl.commit();
            const auto r2 = pl.run({"E93", "--bin-root", pl.binRoot.string()});
            bool same = true;
            for (const auto& [n, b] : before) same = same && readOr(d / n) == b;
            rep.check(r2.exitCode == 7 && same, "BR-006", "recorded result overwritten or rerun accepted: " + rc(r2));
        }
    }
    for (const auto& [field, value] : std::vector<std::pair<std::string, std::string>>{
             {"build_type", "\"Debug\""}, {"fp_mode", "\"fast\""}, {"qt", "false"}, {"compiler", "\"MSVC 19.00.0.0\""}}) {
        Planted pl(env, binsOpts(true, true, {{"release." + field, value}}));
        JsonValue res;
        const auto r = run(pl, res);
        rep.check(r.exitCode == 7 && startsWith(str(res, {"reason"}), "wrong_build: midigenesis release " + field), "BR-007",
                  field + " differing: " + rc(r) + " " + canon(res.find("reason")));
    }
    {
        Planted pl(env, binsOpts(true, true));
        mgh::writeBytes(pl.root / "stray.txt", "uncommitted\n");
        JsonValue res;
        const auto r = run(pl, res);
        rep.check(r.exitCode == 7 && startsWith(str(res, {"reason"}), "dirty_tree"), "BR-008",
                  "dirty tree: " + rc(r) + " " + canon(res.find("reason")));
    }
    // mg_evidence run directly: the driving tree is read before the run folder (inside the planted root) is created,
    // so a committed root with the default output folder is clean; a really dirty root is still refused.
    {
        Planted pl(env, binsOpts(true, true));
        const auto r = pl.evidenceRun({"--entry", "E93", "--bin-root", pl.binRoot.string()});
        const JsonValue res = readJson(pl.resultDir("E93") / "result.json");
        const JsonValue man = readJson(pl.resultDir("E93") / "manifest.json");
        rep.check(r.exitCode == 0 && isStr(res.find("outcome"), "support") && truthy(man.find("driving_clean")), "BR-010",
                  "mg_evidence run on a committed root (default output folder): " + rc(r) + " " +
                      canon(res.find("reason")) + " " + tail(r.err, 400));
    }
    {
        Planted pl(env, binsOpts(true, true));
        mgh::writeBytes(pl.root / "stray.txt", "uncommitted\n");
        const auto r = pl.evidenceRun({"--entry", "E93", "--bin-root", pl.binRoot.string()});
        const JsonValue res = readJson(pl.resultDir("E93") / "result.json");
        rep.check(r.exitCode == 7 && startsWith(str(res, {"reason"}), "dirty_tree"), "BR-011",
                  "mg_evidence run on a dirty root: " + rc(r) + " " + canon(res.find("reason")));
    }
    {
        Planted pl(env, binsOpts(true, true, {{"fixture_set_sha256", "\"" + std::string(64, '0') + "\""}}));
        JsonValue res;
        const auto r = run(pl, res);
        rep.check(r.exitCode == 7 && startsWith(str(res, {"reason"}), "fixture_mismatch"), "BR-009",
                  "fixture mismatch: " + rc(r) + " " + canon(res.find("reason")));
    }
    return rep.finish();
}

// ---- governance.r6_claim_table_rules_frozen ----------------------------------------------------------------------
std::string collapse(const std::string& s) {
    std::istringstream in(s);
    std::string w, out;
    while (in >> w) out += (out.empty() ? "" : " ") + w;
    return out;
}

int caseClaimTableRules(const Env& env) {
    mgh::Report rep("r6_claim_table_rules_frozen");
    const char* const rules = "docs/lab/engineering/rounds/round6/claim-table-rules.md";
    static const char* const required[] = {
        "Support predicate",
        "Holm-adjusted p",
        ("`newly backed` needs at least one contrast entry with that family whose rule holds on the Holm-adjusted p and no "
         "contrast entry of that family whose outcome is contrary"),
        "Any contrary outcome gives `measured: contrary`",
        "Only null outcomes give `measured: null`",
        "Census, check, by_construction and reanalysis entries never change a status",
        "Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with p = 1 and\n  is named",
        "at least six reasons newly backed",
        "Holm across all registered primaries (m = the number of registered primaries with a claim\n  family)",
        "the per-reason families stay as they are",
        "never computes Holm",
    };
    const std::string raw = mgh::readBytes(env.repo / rules);
    const std::string text = collapse(raw);
    for (const char* s : required)
        rep.check(contains(text, collapse(s)), "CT-001", std::string("rules file lacks: ") + s);
    const JsonValue frozen = readJson(env.repo / "scripts/experiments/frozen.json");
    rep.check(str(frozen, {"claim_table_rules", "sha256"}) == mgh::sha256Hex(lf(raw)), "CT-002",
              "rules sha256 differs from the frozen record");
    for (const bool remove : {true, false}) {
        Planted pl(env, binsOpts(true, true));
        const fs::path p = pl.root / rules;
        if (remove) fs::remove(p);
        else mgh::writeBytes(p, mgh::readBytes(p) + "\nOne more rule.\n");
        pl.commit();
        const auto r = pl.run({"E93", "--bin-root", pl.binRoot.string()});
        const JsonValue res = readJson(pl.resultDir("E93") / "result.json");
        rep.check(r.exitCode == 7 && startsWith(str(res, {"reason"}), "rules_not_frozen"), remove ? "CT-003" : "CT-004",
                  std::string(remove ? "missing" : "changed") + " rules: " + rc(r) + " " + canon(res.find("reason")));
    }
    {
        PlantOpts o;
        o.rules = false;
        Planted pl(env, o);
        const auto r = pl.run({"E94", "--dry-run"});
        const JsonValue man = readJson(pl.dryDir("E94") / "manifest.json");
        rep.check(r.exitCode == 0 && isFalse(man.find("claim_table_rules_frozen")), "CT-005",
                  "dry run without rules: " + rc(r) + " " + canon(man.find("claim_table_rules_frozen")));
    }
    return rep.finish();
}

// ---- governance.r6_runner_refuses_changed_hash -------------------------------------------------------------------
int caseRefusesChangedHash(const Env& env) {
    mgh::Report rep("r6_runner_refuses_changed_hash");
    const fs::path freeze = env.repo / "scripts/experiments/freeze.py";
    const auto chk = runProc(env.python.string(), {"-I", freeze.string(), "--check", "--root", env.repo.string()});
    rep.check(chk.exitCode == 0 && contains(chk.out, "frozen: OK"), "RH-001", "repository frozen file: " + chk.out + chk.err);
    Planted pl(env, {});
    auto ok = pl.run({"E94", "--dry-run"});
    rep.check(ok.exitCode == 0 && contains(ok.out, "outcome: support"), "RH-002",
              "baseline E94 dry run: " + rc(ok) + " " + ok.out + " " + ok.err);
    const fs::path exp = pl.root / "docs/lab/round6/experiments-r6.md";
    const std::string text = mgh::readBytes(exp);
    const std::string planted = replaceAll(text, "- **Primary metric**: planted primary of E94",
                                           "- **Primary metric**: planted primary of E94!");
    if (!rep.check(planted != text, "RH-003", "the planted one-character change did not apply")) return rep.finish();
    mgh::writeBytes(exp, planted);
    auto r = pl.run({"E94", "--dry-run"});
    JsonValue res = readJson(pl.dryDir("E94") / "result.json");
    rep.check(r.exitCode == 7 && contains(r.out, "not_run: freeze_mismatch"), "RH-004", "changed entry not refused: " + rc(r) + " " + r.out);
    const std::string reason = str(res, {"reason"});
    rep.check(isStr(res.find("outcome"), "not_run") && startsWith(reason, "freeze_mismatch") && !has(res, "primary"), "RH-005",
              "changed entry result: " + mgh::canonical(res));
    rep.check(contains(reason, "registered") && contains(reason, "computed"), "RH-006",
              "freeze_mismatch reason does not name the registered and computed hashes");
    const JsonValue man = readJson(pl.dryDir("E94") / "manifest.json");
    const JsonValue* checks = man.find("checks");
    rep.check(checks && checks->items.size() == 1 && isStr(checks->items[0].find("step"), "entry_hash") &&
                  isStr(checks->items[0].find("status"), "fail"),
              "RH-007", "analysis or later checks ran after a freeze mismatch: " + canon(checks));
    const std::string newHash = mgh::sha256Hex(entryTexts(lf(planted))["E94"]);
    const std::string oldHash = mgh::sha256Hex(entryTexts(lf(text))["E94"]);
    mgh::writeBytes(exp, replaceAll(planted, oldHash, newHash));
    r = pl.run({"E94", "--dry-run"});
    rep.check(r.exitCode == 7 && contains(r.out, "freeze_mismatch"), "RH-008",
              "entry + Index edit not refused by the frozen file: " + rc(r) + " " + r.out);
    const auto w = pl.python({freeze.string(), "--write", "--root", pl.root.string()});
    rep.check(w.exitCode == 7, "RH-009", "freeze.py --write changed a recorded hash (" + rc(w) + "): " + w.out);
    r = pl.run({"E99", "--dry-run"});
    rep.check(r.exitCode == 2 && !fs::exists(pl.dryDir("E99")), "RH-010",
              "unknown entry: " + rc(r) + ", folder written " + (fs::exists(pl.dryDir("E99")) ? "True" : "False"));
    r = pl.run({"Ex1", "--dry-run"});
    rep.check(r.exitCode == 2, "RH-011", "malformed entry id: " + rc(r));
    r = pl.run({"E96", "--dry-run"});
    res = readJson(pl.dryDir("E96") / "result.json");
    rep.check(r.exitCode == 7 && startsWith(str(res, {"reason"}), "analysis_missing"), "RH-012",
              "E96 without analysis: " + rc(r) + " " + mgh::canonical(res));
    return rep.finish();
}

// ---- governance.r6_runner_null_report ----------------------------------------------------------------------------
int caseNullReport(const Env& env) {
    mgh::Report rep("r6_runner_null_report");
    const std::regex nullWording(R"(\bnull\b|not distinguished)", std::regex::icase);
    Planted pl(env, {});
    auto r = pl.run({"E90", "--dry-run"});
    JsonValue res = readJson(pl.dryDir("E90") / "result.json");
    std::string md = readOr(pl.dryDir("E90") / "result.md");
    const JsonValue* p = res.find("primary");
    rep.check(r.exitCode == 0 && isStr(res.find("outcome"), "null"), "NR-001", "E90: " + rc(r) + " outcome " + canon(res.find("outcome")));
    for (const char* k : {"estimate", "interval", "p_raw", "mde", "n"})
        rep.check(p && !isNull(p->find(k)), "NR-002", std::string("E90 primary.") + k + " missing");
    const JsonValue* praw = p ? p->find("p_raw") : nullptr;
    rep.check(isFloat(praw) && std::stod(praw->text) >= 0.05, "NR-003", "E90 raw p " + canon(praw));
    rep.check(contains(md, "MDE at the achieved n: 0.83"), "NR-004", "E90 result.md does not state the MDE");
    rep.check(contains(str(res, {"paper_consequence"}), "if no effect at the stated MDE"), "NR-005",
              "E90 paper consequence not quoted from the entry");
    r = pl.run({"E91", "--dry-run"});
    res = readJson(pl.dryDir("E91") / "result.json");
    md = readOr(pl.dryDir("E91") / "result.md");
    rep.check(r.exitCode == 0 && isStr(res.find("outcome"), "not_estimable"), "NR-006",
              "E91: " + rc(r) + " outcome " + canon(res.find("outcome")));
    const JsonValue* cov = res.find("coverage");
    rep.check(contains(str(res, {"reason"}), "arm B") && cov && cov->kind == JsonValue::Kind::Array && cov->items.size() == 2,
              "NR-007", "E91 reason/coverage: " + canon(res.find("reason")) + " " + canon(cov));
    rep.check(!std::regex_search(md, nullWording), "NR-008", "E91 result.md uses the null wording");
    rep.check(isNull(res.find("paper_consequence")), "NR-009", "E91 quotes a paper consequence");
    std::vector<JsonValue> ex;
    {
        std::istringstream in(readOr(pl.dryDir("E91") / "attempts.jsonl"));
        std::string line;
        while (std::getline(in, line)) if (contains(line, "\"exclusion\"")) ex.push_back(mgh::parseJson(line));
    }
    rep.check(ex.size() == 1 && contains(str(ex[0], {"reason"}), "pre-declared") && isInt(res.find("exclusions"), 1), "NR-010",
              "E91 exclusion not logged: " + std::to_string(ex.size()) + " " + canon(res.find("exclusions")));
    rep.check(isInt(readJson(pl.dryDir("E91") / "manifest.json").find("exclusions"), 1), "NR-011", "E91 manifest exclusion count");
    rep.check(contains(md, "| arm | recorded | required |") &&
                  contains(replaceAll(md, "not estimable", "Not estimable"), "Not estimable"),
              "NR-012", "E91 coverage table not rendered");
    r = pl.run({"E97", "--dry-run"});
    res = readJson(pl.dryDir("E97") / "result.json");
    md = readOr(pl.dryDir("E97") / "result.md");
    rep.check(r.exitCode == 5 && isStr(res.find("outcome"), "not_run") && contains(str(res, {"reason"}), "invalid_result"), "NR-013",
              "E97 missing MDE accepted: " + rc(r) + " " + mgh::canonical(res));
    rep.check(contains(str(res, {"reason"}), "mde"), "NR-014", "E97 refusal does not name the MDE");
    rep.check(!std::regex_search(md, nullWording), "NR-015", "E97 result.md uses the null wording for a not_run");
    return rep.finish();
}

// ---- evidence.r7_runner_failure_standins (MG-975) -----------------------------------------------------------------
// A planted E93 analysis makes one studio call with a 5 s timeout; the studio CLI of the planted --dev-bin folder is the
// stand-in mg_studio_failure_standin. Each failure gives the records the runner writes today (hand-written below):
// the attempt call line (exit, ok null, error_code null, envelope_sha256 null), the MG-909 listing line (same exit, the
// sha256 of the empty output, the recorded file empty) and an unchanged run (exit 0, the analysis's own outcome).
const char* const kStandinAnalysis =
    "def analyze(ctx):\n"
    "    code, env = ctx.studio(\"release\", \"midigenesis_studio_core\", [\"info\", \"--input\", str(ctx.root / \"song.json\")],\n"
    "                           timeout=5)\n"
    "    return {\"outcome\": \"contrary\", \"primary\": {\"metric\": \"stand-in call\", \"estimate\": 0.0, \"interval\": None,\n"
    "            \"p_raw\": None, \"mde\": \"not_applicable (stand-in)\", \"n\": 1},\n"
    "            \"secondaries\": [{\"exit\": \"timeout\" if code is None else code, \"envelope\": env is not None}]}\n";

int caseFailureStandins(const Env& env) {
    mgh::Report rep("r7_runner_failure_standins");
    struct Mode {
        const char* name;
        const char* exitJson;  // the attempt line's exit as the runner writes it
        const char* id;
    };
    std::vector<Mode> modes = {{"hang", "\"timeout\"", "FS-002"}};
#ifdef _WIN32
    modes.insert(modes.begin(), {"crash", "3221225477", "FS-001"});
    modes.push_back({"startfail", "3221225794", "FS-003"});
#else
    modes.insert(modes.begin(), {"crash", "-6", "FS-001"});
#endif
    const std::string empty = mgh::sha256Hex("");
    for (const auto& m : modes) {
        Planted pl(env, {});
        mgh::writeBytes(pl.root / "scripts/experiments/e93/analysis.py", kStandinAnalysis);
        const fs::path dev = pl.tmp / "devbin";
        fs::create_directories(dev);
        fs::copy_file(env.standin, dev / exeName("midigenesis_studio_core"));
        const auto r = pl.run({"E93", "--dev-bin", dev.string()}, {}, {{"MG_STUDIO_STANDIN", m.name}});
        const fs::path d = pl.dryDir("E93");
        const std::string label = std::string(m.name) + ": ";
        std::vector<JsonValue> calls;
        for (const auto& x : jsonLines(readOr(d / "attempts.jsonl"))) if (isStr(x.find("kind"), "call")) calls.push_back(x);
        const JsonValue* c = calls.size() == 1 ? &calls[0] : nullptr;
        rep.check(r.exitCode == 0 && c && canon(c->find("exit")) == m.exitJson && isNull(c->find("ok")) &&
                      isNull(c->find("error_code")) && isNull(c->find("envelope_sha256")) &&
                      isStr(c->find("program"), "midigenesis_studio_core"),
                  m.id, label + "attempt call line: " + rc(r) + " " + canon(c) + " " + tail(r.err, 300));
        const auto idx = jsonLines(readOr(d / "recorded/index.jsonl"));
        const JsonValue* ln = idx.size() == 1 ? &idx[0] : nullptr;
        rep.check(ln && canon(ln->find("exit")) == m.exitJson && isStr(ln->find("sha256"), empty) &&
                      isStr(ln->find("path"), "recorded/call-0001.json") && readOr(d / "recorded/call-0001.json").empty() &&
                      fs::is_regular_file(d / "recorded/call-0001.json"),
                  "FS-004", label + "listing line: " + canon(ln));
        const JsonValue res = readJson(d / "result.json");
        const JsonValue* sec = at(res, {"secondaries"});
        rep.check(isStr(res.find("outcome"), "contrary") && sec && sec->items.size() == 1 &&
                      canon(sec->items[0].find("exit")) == m.exitJson && isFalse(sec->items[0].find("envelope")),
                  "FS-005", label + "result: " + mgh::canonical(res));
    }
    return rep.finish();
}

// ==== MG-1083b (Round 8, family D slice B): test_deviation.py and test_unvalidated_method.py converted ============
// Assertion maps: specs/1083b-mg-1083b-runner-family-d-tests-converted/evidence/. Expected values are hand-written
// here or are the `expect` fields of the committed planted fixtures; the statistics oracle's internal logs
// (stats.CALLS, stats.CLUSTER_BOOTSTRAPS) are checked end to end through the retained runner, which reports them.

const char* const kSectionBegin = "<!-- mg-deviation-report:begin -->";  // run_experiment.py SECTION_BEGIN
const char* const kSectionEnd = "<!-- mg-deviation-report:end -->";

fs::path evidenceTool(const Env& env) { return fs::path(env.studio).parent_path() / exeName("mg_evidence"); }

std::vector<std::string> splitLf(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == '\n') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    out.push_back(cur);
    return out;
}

// test_deviation.py between(): text before the section, the section with its markers, text after it.
bool between(const std::string& text, std::string& head, std::string& section, std::string& rest) {
    const auto b = text.find(kSectionBegin);
    const auto e = text.find(kSectionEnd);
    if (b == std::string::npos || e == std::string::npos || e < b) return false;
    const auto end = e + std::string(kSectionEnd).size();
    head = text.substr(0, b);
    section = text.substr(b, end - b);
    rest = text.substr(end);
    return true;
}

std::vector<std::string> statsMethods(const fs::path& runDir) {
    std::vector<std::string> out;
    for (const auto& x : jsonLines(readOr(runDir / "attempts.jsonl")))
        if (isStr(x.find("kind"), "stats")) out.push_back(str(x, {"method"}));
    return out;
}

std::string joinList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
    return s + "]";
}

// ---- governance.r6_deviation_planted ------------------------------------------------------------------------------
// Each planted run of tests/r6/runner/planted_deviations becomes a run folder (manifest.json, result.json,
// attempts.jsonl) and a planted root whose scripts/experiments/eNN/declared.json is committed at the fixture's
// analysis-commit time; `mg_evidence deviations` (the native report run_experiment.py forwards to) must give exactly
// the fixture's hand-written `expect`.
int caseDeviationPlanted(const Env& env) {
    mgh::Report rep("r6_deviation_planted");
    const fs::path tool = evidenceTool(env);
    std::error_code ec;
    if (!rep.check(!env.studio.empty() && fs::is_regular_file(tool, ec), "DP-000", "mg_evidence not found beside --studio-core"))
        return rep.finish();
    const fs::path tmp = freshTemp("mg1083b-dev-");
    std::vector<fs::path> fixtures;
    for (const auto& e : fs::directory_iterator(env.repo / "tests/r6/runner/planted_deviations"))
        if (e.path().extension() == ".json") fixtures.push_back(e.path());
    std::sort(fixtures.begin(), fixtures.end());
    std::set<std::string> classes;
    int n = 0;
    for (const auto& path : fixtures) {
        const std::string name = path.filename().string();
        const JsonValue fx = readJson(path);
        const fs::path run = tmp / ("run-" + path.stem().string());
        const fs::path root = tmp / ("root-" + path.stem().string());
        mgh::writeBytes(run / "manifest.json", mgh::canonical(*fx.find("manifest")) + "\n");
        mgh::writeBytes(run / "result.json", mgh::canonical(*fx.find("result")) + "\n");
        std::string attempts;
        if (const JsonValue* a = fx.find("attempts"))
            for (const auto& x : a->items) attempts += mgh::canonical(x) + "\n";
        mgh::writeBytes(run / "attempts.jsonl", attempts);
        std::string eid = str(fx, {"manifest", "entry"});
        std::string nn = eid.size() > 1 ? eid.substr(1) : "";
        while (nn.size() < 2) nn = "0" + nn;
        const fs::path folder = root / "scripts/experiments" / ("e" + nn);
        fs::create_directories(folder);
        const JsonValue* declared = fx.find("declared");
        if (declared && declared->kind == JsonValue::Kind::Object)
            mgh::writeBytes(folder / "declared.json", mgh::canonical(*declared) + "\n");
        mgh::writeBytes(folder / "analysis.py", "# planted\n");
        const JsonValue* when = fx.find("analysis_committed_utc");
        if (when && when->kind == JsonValue::Kind::String) {
            const std::vector<std::pair<std::string, std::string>> dates = {{"GIT_AUTHOR_DATE", when->text},
                                                                            {"GIT_COMMITTER_DATE", when->text}};
            const std::vector<std::string> id = {"-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid",
                                                 "-c", "core.autocrlf=false", "-c", "commit.gpgsign=false", "-C",
                                                 root.string()};
            for (const std::vector<std::string>& cmd : {std::vector<std::string>{"init", "-q"},
                                                        std::vector<std::string>{"add", "-A"},
                                                        std::vector<std::string>{"commit", "-q", "-m", "planted"}}) {
                std::vector<std::string> a = id;
                a.insert(a.end(), cmd.begin(), cmd.end());
                runProc(env.git.string(), a, {}, dates, 120.0);
            }
        }
        const auto r = runProc(tool.string(), {"deviations", run.string(), "--root", root.string()}, tmp);
        JsonValue repJ{JsonValue::Kind::Object};
        try {
            repJ = mgh::parseJson(r.out);
        } catch (const std::exception&) {
        }
        std::vector<std::string> got, want, details;
        std::map<std::string, int> wantCounts = {{"major", 0}, {"minor", 0}};
        if (const JsonValue* f = repJ.find("findings"))
            for (const auto& x : f->items) {
                got.push_back(str(x, {"class"}) + "/" + str(x, {"severity"}));
                details.push_back(str(x, {"detail"}));
            }
        if (const JsonValue* w = fx.find("expect"))
            for (const auto& x : w->items) {
                if (x.items.size() != 2) continue;
                want.push_back(x.items[0].text + "/" + x.items[1].text);
                classes.insert(x.items[0].text);
                ++wantCounts[x.items[1].text];
            }
        ++n;
        rep.check(r.exitCode == 0 && got == want, "DP-001",
                  name + ": expected " + joinList(want) + ", found " + joinList(got) + " " + joinList(details) + " " + rc(r) +
                      " " + tail(r.err, 300));
        rep.check(isInt(at(repJ, {"counts", "major"}), wantCounts["major"]) &&
                      isInt(at(repJ, {"counts", "minor"}), wantCounts["minor"]),
                  "DP-002", name + ": counts " + canon(repJ.find("counts")));
        rep.check(contains(str(repJ, {"registry"}), "no third-party registry"), "DP-003", name + ": registry statement missing");
    }
    std::set<std::string> need;
    for (int i = 1; i <= 10; ++i) need.insert("D" + std::to_string(i));
    for (int i = 1; i <= 6; ++i) need.insert("X" + std::to_string(i));
    rep.check(classes == need, "DP-004", "planted classes differ from D1-D10 and X1-X6");
    rep.check(n == 12, "DP-005", "planted runs " + std::to_string(n) + ", expected 12 (D1-D10, extras, clean)");
    removeTree(tmp);
    return rep.finish();
}

// The planted call-log analysis (test_deviation.py report, stats.CALLS): spearman_bootstrap_ci calls spearman inside
// and median is no logged method, so the log holds the outermost calls only.
const char* const kCallLogAnalysis =
    "import _common\n"
    "import stats as S\n"
    "\n"
    "\n"
    "def analyze(ctx):\n"
    "    rho = S.spearman([1, 2, 3, 4, 5], [2, 1, 4, 3, 5])\n"
    "    S.spearman_bootstrap_ci([1, 2, 3, 4, 5, 6], [2, 1, 4, 3, 6, 5], resamples=200)\n"
    "    S.median([1, 2, 3])\n"
    "    out = _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)\n"
    "    out[\"secondaries\"] = [{\"rho\": rho}]\n"
    "    return out\n";

// ---- governance.r6_deviation_report -------------------------------------------------------------------------------
int caseDeviationReport(const Env& env) {
    mgh::Report rep("r6_deviation_report");
    {  // DR-001: the statistics call log keeps outermost calls only and leaves results unchanged
        Planted pl(env, {});
        mgh::writeBytes(pl.root / "scripts/experiments/e94/analysis.py", kCallLogAnalysis);
        const auto r = pl.run({"E94", "--dry-run"});
        const fs::path d = pl.dryDir("E94");
        const std::vector<std::string> want = {"spearman", "percentile_bootstrap_ci", "wilcoxon_signed_rank_exact",
                                               "percentile_bootstrap_ci"};
        const JsonValue res = readJson(d / "result.json");
        const JsonValue* sec = at(res, {"secondaries"});
        const JsonValue* rho = sec && sec->items.size() == 1 ? sec->items[0].find("rho") : nullptr;
        const bool rhoOk = rho && rho->kind == JsonValue::Kind::Number && std::abs(std::stod(rho->text) - 0.8) <= 1e-12;
        rep.check(r.exitCode == 0 && statsMethods(d) == want && rhoOk, "DR-001",
                  "stats call log: " + joinList(statsMethods(d)) + " rho " + canon(rho) + " " + rc(r) + " " + tail(r.err, 300));
    }
    Planted pl(env, {});
    const fs::path d = pl.dryDir("E94");
    auto r = pl.run({"E94", "--dry-run"});
    std::string text = lf(readOr(d / "deviations.md"));
    const auto lines = jsonLines(readOr(d / "attempts.jsonl"));
    rep.check(r.exitCode == 0 && isStr(readJson(d / "result.json").find("outcome"), "support"), "DR-002",
              "clean run: " + rc(r) + " " + tail(r.err, 300));
    std::string h, s, t;
    rep.check(contains(text, kSectionBegin) && between(text, h, s, t) && contains(s, "\nnone\n") &&
                  contains(text, "Registry: internal. Entry E94") && contains(text, "no third-party registry"),
              "DR-003", "clean section: " + text);
    rep.check(statsMethods(d) == std::vector<std::string>{"wilcoxon_signed_rank_exact", "percentile_bootstrap_ci"}, "DR-004",
              "stats lines: " + joinList(statsMethods(d)));
    bool contiguous = true;
    for (std::size_t i = 0; i < lines.size(); ++i) contiguous = contiguous && isInt(lines[i].find("seq"), static_cast<long long>(i + 1));
    rep.check(contiguous, "DR-005", "attempt sequence not contiguous");
    r = pl.run({"E90", "--dry-run"});  // a second entry, clean, for the summary
    const fs::path cleanCopy = pl.dryDir("E90");
    rep.check(r.exitCode == 0, "DR-006", "E90 run: " + rc(r));
    // a planted declaration: arm B declared, the analysis reports no achieved arms -> D1, outcome unchanged
    mgh::writeBytes(pl.root / "scripts/experiments/e94/declared.json",
                    "{\n  \"arms\": {\n    \"B\": 12\n  },\n  \"schema\": \"midigenesis.r6.declared.v1\"\n}\n");
    r = pl.run({"E94", "--dry-run"});
    text = lf(readOr(d / "deviations.md"));
    const std::string d1 = "- D1 (major) comparison_not_run: arm B declared n 12, achieved 0";
    rep.check(r.exitCode == 0 && isStr(readJson(d / "result.json").find("outcome"), "support"), "DR-007",
              "D1 run changed the outcome: " + rc(r));
    rep.check(contains(text, d1), "DR-008", "D1 not reported: " + text);
    // hand notes kept, a deleted finding restored
    std::string head, section, rest;
    between(text, head, section, rest);
    const std::string edited = head + replaceAll(section, d1 + "\n", "") + "\n\n## Notes by the analyst\n\nArm B was dropped; see the lab note.\r\n";
    mgh::writeBytes(d / "deviations.md", edited);
    r = pl.run({"deviations", d.string(), "--write"});
    std::string after = readOr(d / "deviations.md");
    std::string h2, s2, t2, he, se, te;
    const bool split = between(after, h2, s2, t2) && between(edited, he, se, te);
    rep.check(r.exitCode == 0 && split && h2 == head && t2 == te && s2 == section, "DR-009",
              "regenerate: " + rc(r) + "\n" + after);
    JsonValue repJ{JsonValue::Kind::Object};
    try {
        repJ = mgh::parseJson(r.out);
    } catch (const std::exception&) {
    }
    rep.check(isStr(repJ.find("schema"), "midigenesis.r6.deviations.v1") && isInt(at(repJ, {"counts", "major"}), 1) &&
                  isInt(at(repJ, {"counts", "minor"}), 0),
              "DR-010", "report json: " + mgh::canonical(repJ));
    // a file without markers gets the section appended
    mgh::writeBytes(d / "deviations.md", "# Deviations E94\n\nwritten before MG-706\n");
    r = pl.run({"deviations", d.string(), "--write"});
    after = readOr(d / "deviations.md");
    const std::string endLine = std::string(kSectionEnd) + "\n";
    rep.check(startsWith(after, std::string("# Deviations E94\n\nwritten before MG-706\n\n") + kSectionBegin) &&
                  after.size() >= endLine.size() && after.compare(after.size() - endLine.size(), endLine.size(), endLine) == 0,
              "DR-011", "append without markers: " + after);
    // a missing run file is named, never turned into a finding
    const fs::path gone = pl.tmp / "no-result";
    fs::create_directories(gone);
    mgh::writeBytes(gone / "manifest.json", mgh::readBytes(d / "manifest.json"));
    r = pl.run({"deviations", gone.string()});
    JsonValue goneJ{JsonValue::Kind::Object};
    if (r.exitCode == 0) {
        try {
            goneJ = mgh::parseJson(r.out);
        } catch (const std::exception&) {
        }
    }
    const JsonValue* nc = goneJ.find("not_checked");
    rep.check(nc && nc->items.size() >= 2 && isStr(&nc->items[0], "result.json (missing or unreadable)") &&
                  isStr(&nc->items[1], "attempts.jsonl (missing or unreadable)"),
              "DR-012", "missing files not named: " + mgh::canonical(goneJ));
    // round summary
    const fs::path out = pl.tmp / "summary.md";
    r = pl.run({"deviation-summary", cleanCopy.string(), d.string(), "--out", out.string()});
    const std::string summary = readOr(out);
    const std::regex e90Row(R"(^\| E90 \| \w+ \| 0 \| 0 \| none \|$)");
    bool e90 = false;
    for (const auto& line : splitLf(summary)) e90 = e90 || std::regex_match(line, e90Row);
    rep.check(r.exitCode == 0 && e90 && contains(summary, "| E94 | support | 1 | 0 | D1 |") &&
                  contains(summary, "no third-party registry"),
              "DR-013", "summary: " + rc(r) + "\n" + summary);
    // exit codes
    const std::vector<std::pair<std::vector<std::string>, int>> codes = {
        {{"deviations"}, 2}, {{"deviation-summary"}, 2}, {{"deviations", (pl.tmp / "missing").string()}, 3}};
    for (const auto& [args, want] : codes) {
        r = pl.run(args);
        rep.check(r.exitCode == want, "DR-014", args[0] + " " + rc(r) + ", want " + std::to_string(want));
    }
    // the runner imports no network client and opens no connection (comments stripped; the E15 poller imports socket
    // for its address-family constants only)
    const std::regex importNet(R"(^\s*(import|from)\s+(http|urllib|requests|ssl)\b)");
    const std::regex connect(R"(\bsocket\.(socket|create_connection)\(|\.connect\(|urlopen\()");
    bool net = false;
    for (const auto& raw : splitLf(lf(mgh::readBytes(env.repo / "scripts/experiments/run_experiment.py")))) {
        const std::string code = raw.substr(0, raw.find('#'));
        net = net || std::regex_search(code, importNet) || std::regex_search(code, connect);
    }
    rep.check(!net, "DR-015", "the runner imports a network client or opens a connection");
    return rep.finish();
}

// ---- governance.r6_runner_refuses_unvalidated_method (MG-721) ----------------------------------------------------
const char* const kValidatedIds[] = {"bh_fdr", "cluster_bootstrap_ci", "cluster_mean_t", "cohen_kappa", "exact_binomial",
                                     "exact_mcnemar", "fisher_exact", "hodges_lehmann", "holm", "icc_oneway",
                                     "kendall_tau_b", "mann_whitney_auc", "percentile_bootstrap_ci", "permutation_test",
                                     "rule_of_three", "sign_test", "spearman", "tost", "wilcoxon_signed_rank_exact",
                                     "wilson_ci"};

std::string clusterAnalysis(long long k) {
    return "import _common\nimport stats as S\n\nK = " + std::to_string(k) +
           "\n\n\ndef analyze(ctx):\n    clusters = [[0.4 + 0.01 * i, 0.6 - 0.01 * i] for i in range(K)]\n"
           "    S.cluster_bootstrap_ci(clusters, resamples=200)\n"
           "    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)\n";
}

// A cluster resample made inside another method (test_unvalidated_method.py FR-012 "directly or inside").
std::string nestedAnalysis(const std::string& call) {
    return "import _common\nimport stats as S\n\n\ndef analyze(ctx):\n"
           "    cl = [[0.1 * i, 0.2 * i] for i in range(1, 6)]\n    " + call + "\n"
           "    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)\n";
}

JsonValue jnum(long long v) {
    JsonValue x;
    x.kind = JsonValue::Kind::Number;
    x.text = std::to_string(v);
    return x;
}

int caseUnvalidatedMethod(const Env& env, const fs::path& evidence) {
    const std::string name = "r6_runner_refuses_unvalidated_method";
    mgh::Report rep(name);
    std::vector<std::string> failures;
    auto chk = [&](bool cond, const std::string& id, const std::string& msg) {
        if (!cond) failures.push_back(id + ": " + msg);
        return rep.check(cond, id, msg);
    };
    JsonValue runs{JsonValue::Kind::Object};
    const std::string realText = mgh::readBytes(env.repo / "scripts/experiments/validated_methods.json");
    const JsonValue real = mgh::parseJson(realText);
    std::set<std::string> ids, want(std::begin(kValidatedIds), std::end(kValidatedIds)), described;
    if (const JsonValue* m = real.find("methods"))
        for (const auto& [k, v] : m->members) ids.insert(k);
    chk(ids == want, "UM-001", "validated_methods.json ids differ from the 20 hand-listed ids");
    const auto dr = runProc(env.studio, {"studio", "stats", "describe", "--json"}, {}, {}, 120.0);
    try {
        const JsonValue dj = mgh::parseJson(dr.out);
        if (const JsonValue* vm = at(dj, {"result", "validated_methods"}))
            for (const auto& [k, v] : vm->members) described.insert(k);
    } catch (const std::exception&) {
    }
    chk(described == want, "UM-002", "`studio stats describe` validated ids differ from the hand list: " + tail(dr.out, 300));
    const JsonValue* kv = at(real, {"methods", "cluster_bootstrap_ci", "min_clusters"});
    const bool haveK = kv && kv->kind == JsonValue::Kind::Number;
    const long long k = haveK ? std::stoll(kv->text) : 0;
    runs.members["min_clusters"] = haveK ? *kv : JsonValue{};
    // a two-stage resample inside another method is recorded once with its 5 clusters (planted minimum 5)
    JsonValue planted5 = real;
    planted5.members["methods"].members["cluster_bootstrap_ci"].members["min_clusters"] = jnum(5);
    for (const auto& [method, call] : std::vector<std::pair<std::string, std::string>>{
             {"hodges_lehmann", "S.hodges_lehmann([], clusters=cl, resamples=50)"},
             {"bca_ci", "S.bca_ci(None, clusters=cl, resamples=50)"},
             {"rank_biserial_row", "S.rank_biserial_row([], clusters=cl, resamples=50)"}}) {
        Planted pl(env, {});
        mgh::writeBytes(pl.root / "scripts/experiments/validated_methods.json", mgh::canonical(planted5) + "\n");
        mgh::writeBytes(pl.root / "scripts/experiments/e94/analysis.py", nestedAnalysis(call));
        const auto r = pl.run({"E94", "--dry-run"});
        std::string detail = "(no cluster_count step)";
        for (const auto& x : jsonLines(readOr(pl.dryDir("E94") / "attempts.jsonl")))
            if (isStr(x.find("step"), "cluster_count")) detail = str(x, {"status"}) + ": " + str(x, {"detail"});
        const bool once5 = detail == "pass: 1 cluster bootstrap(s), smallest 5 >= 5";
        JsonValue logged{JsonValue::Kind::Array};
        if (once5) logged.items.push_back(jnum(5));
        runs.members["inside_" + method] = logged;
        chk(r.exitCode == 0 && once5, "UM-003",
            "cluster resample inside " + method + " not recorded once with 5 clusters: " + detail + " " + rc(r) + " " + tail(r.err, 300));
    }
    PlantOpts o;
    o.editEntries = [](std::string text) {
        text = replaceAll(text, "wilcoxon_signed_rank_exact, unvalidated_test", "wilcoxon_signed_rank_exact, bca_ci");
        const auto e94 = text.find("## E94");
        if (e94 != std::string::npos) {
            const std::string from = "wilcoxon_signed_rank_exact, percentile_bootstrap_ci";
            const auto at94 = text.find(from, e94);
            if (at94 != std::string::npos) text.replace(at94, from.size(), "wilcoxon_signed_rank_exact, cluster_bootstrap_ci");
        }
        return text;
    };
    {
        Planted pl(env, o);
        mgh::writeBytes(pl.root / "scripts/experiments/validated_methods.json", realText);
        auto r = pl.run({"E92", "--dry-run"});
        JsonValue res = readJson(pl.dryDir("E92") / "result.json");
        JsonValue unlisted{JsonValue::Kind::Object};
        unlisted.members["exit"] = jnum(r.exitCode);
        unlisted.members["reason"] = res.find("reason") ? *res.find("reason") : JsonValue{};
        runs.members["unlisted"] = unlisted;
        chk(r.exitCode == 7 && isStr(res.find("reason"), "method_not_validated: bca_ci") && !has(res, "primary"), "UM-004",
            "unlisted id not refused before the analysis: " + rc(r) + " " + mgh::canonical(res));
        if (!haveK) {
            chk(false, "UM-005", "cluster_bootstrap_ci has no validated cluster count; the gate cannot be exercised");
        } else {
            const fs::path analysis = pl.root / "scripts/experiments/e94/analysis.py";
            for (const long long clusters : {k - 1, k}) {
                // same size and same second as the previous write: drop the cached bytecode so it is not reused
                removeTree(analysis.parent_path() / "__pycache__");
                mgh::writeBytes(analysis, clusterAnalysis(clusters));
                r = pl.run({"E94", "--dry-run"});
                const fs::path d = pl.dryDir("E94");
                res = readJson(d / "result.json");
                JsonValue row{JsonValue::Kind::Object};
                row.members["exit"] = jnum(r.exitCode);
                row.members["outcome"] = res.find("outcome") ? *res.find("outcome") : JsonValue{};
                row.members["reason"] = res.find("reason") ? *res.find("reason") : JsonValue{};
                runs.members["clusters_" + std::to_string(clusters)] = row;
                if (clusters < k) {
                    chk(r.exitCode == 7 && isStr(res.find("reason"), "method_not_validated: cluster_bootstrap_ci below " +
                                                                     std::to_string(k) + " clusters"),
                        "UM-006", std::to_string(clusters) + " clusters not refused: " + rc(r) + " " + mgh::canonical(res));
                    chk(contains(readOr(d / "deviations.md"), "cluster_bootstrap_ci below"), "UM-007",
                        "the withheld result is not logged in deviations.md");
                } else {
                    chk(r.exitCode == 0 && isStr(res.find("outcome"), "support"), "UM-008",
                        std::to_string(clusters) + " clusters (the minimum) refused: " + rc(r) + " " + mgh::canonical(res));
                }
            }
        }
    }
    if (!evidence.empty()) {
        JsonValue doc{JsonValue::Kind::Object};
        doc.members["test"] = jstr(name);
        JsonValue f{JsonValue::Kind::Array};
        for (const auto& x : failures) f.items.push_back(jstr(x));
        doc.members["failures"] = f;
        doc.members["runs"] = runs;
        mgh::writeBytes(evidence, mgh::canonical(doc) + "\n");
    }
    return rep.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_runner_harness, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_runner_harness <case> --repo DIR --python EXE --git EXE [--midigenesis EXE --studio-core EXE]\n");
        return 2;
    }
    const std::string which = argv[1];
    Env env;
    fs::path evidence;
    for (int i = 2; i + 1 < argc; i += 2) {
        const std::string k = argv[i];
        const std::string v = argv[i + 1];
        if (k == "--repo") env.repo = fs::path(v);
        else if (k == "--python") env.python = fs::path(v);
        else if (k == "--git") env.git = fs::path(v);
        else if (k == "--midigenesis") env.midigenesis = v;
        else if (k == "--studio-core") env.studio = v;
        else if (k == "--standin") env.standin = v;
        else if (k == "--evidence") evidence = fs::path(v);
    }
    const std::map<std::string, std::function<int(const Env&)>> cases = {
        {"runner", caseRunner}, {"method_gate", caseMethodGate}, {"raw_p_only", caseRawPOnly},
        {"wrong_build", caseWrongBuild}, {"bin_root", caseBinRoot}, {"claim_table_rules_frozen", caseClaimTableRules},
        {"refuses_changed_hash", caseRefusesChangedHash}, {"null_report", caseNullReport},
        {"failure_standins", caseFailureStandins}, {"deviation_planted", caseDeviationPlanted},
        {"deviation_report", caseDeviationReport},
        {"unvalidated_method", [&evidence](const Env& e) { return caseUnvalidatedMethod(e, evidence); }}};
    const auto it = cases.find(which);
    if (it == cases.end() || env.repo.empty() || env.python.empty() || env.git.empty()) {
        std::fprintf(stderr, "r6_runner_harness: unknown case or missing --repo/--python/--git\n");
        return 2;
    }
    try {
        return it->second(env);
    } catch (const std::exception& e) {
        std::printf("FAIL %s: exception: %s\n", which.c_str(), e.what());
        return 1;
    }
}
