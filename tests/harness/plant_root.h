// MG-1083c2 (Round 8): the C++ port of tests/r6/runner/plant.py (Planted, PlantOpts) and the helpers it uses, moved
// unchanged out of tests/r6/runner/runner_harness.cpp (MG-972/MG-1083b) so every converted harness shares one port.
// A planted root under a fresh temporary folder: the fixture registry with computed Index hashes, claim-table rules,
// validated methods, the fixture analyses e90-e97 (Python fixtures the runner executes), the fixture manifest, the song,
// then `freeze.py --write`; optional frozen binaries, evidence-build record and git commit. Product-free: standard
// library and tests/harness only. Planted and development inputs only; never a holdout path.
#pragma once

#include "files.h"
#include "json_canon.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace mgh::plant {

namespace fs = std::filesystem;
using mgh::JsonValue;

struct Env {
    fs::path repo, python, git;
    std::string midigenesis, studio, standin;
};

inline std::string exeName(const std::string& n) {
#ifdef _WIN32
    return n + ".exe";
#else
    return n;
#endif
}

inline std::string lf(std::string s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') continue;
        out += s[i];
    }
    return out;
}

inline bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }
inline JsonValue readJson(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return JsonValue{JsonValue::Kind::Object};
    return mgh::parseJson(mgh::readBytes(p));
}

inline JsonValue jstr(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}

// ---- entry hashes (test-only: the Index hash is the sha256 of the text from `## Exx` up to the next `## ` line) ----
inline std::map<std::string, std::string> entryTexts(const std::string& text) {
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

inline std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

// Removes a tree with read-only files (git objects), as tests/r6/runner/tmpclean.py does.
inline void removeTree(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) return;
    for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        std::error_code e2;
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, e2);
    }
    fs::remove_all(p, ec);
}

inline fs::path freshTemp(const std::string& prefix) {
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

inline mgh::RunResult runProc(const std::string& program, std::vector<std::string> args, const fs::path& cwd = {},
                       std::vector<std::pair<std::string, std::string>> env = {}, double timeout = 600.0) {
    mgh::RunSpec s;
    s.program = program;
    s.args = std::move(args);
    s.workingDir = cwd.empty() ? std::string() : cwd.string();
    s.env = std::move(env);
    s.timeoutSeconds = timeout;
    return mgh::run(s);
}

inline JsonValue versionJson(const fs::path& exe) {
    const auto r = runProc(exe.string(), {"--version", "--json"}, {}, {}, 60.0);
    std::string last;
    std::istringstream in(r.out);
    std::string line;
    while (std::getline(in, line)) {
        if (line.find_first_not_of(" \t\r") != std::string::npos) last = line;
    }
    return mgh::parseJson(last);
}

inline const char* const kValidated =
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
        // MG-2084: the guard of run and run-all fails closed without the dated sealed list
        copy(env.repo / "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json", root / "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json");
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

}  // namespace mgh::plant
