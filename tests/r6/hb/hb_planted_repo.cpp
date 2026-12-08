// MG-971: see hb_planted_repo.h.
#include "hb_planted_repo.h"

#include "files.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cstdio>
#include <system_error>

namespace hb {

const char* const kRecord = "docs/lab/engineering/rounds/round6/evidence-build.json";
const char* const kPreconditions = "docs/lab/engineering/rounds/round6/evidence-build-preconditions.json";
const char* const kParserInputs = "docs/lab/engineering/rounds/round6/parser-inputs.json";
const char* const kLedger = ".autonomy/ledger.json";

namespace {
const char* const kCompiler = "MSVC 19.51.36260.0";

std::string trimmed(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}
}  // namespace

const std::vector<std::string>& laterIds() {
    static const std::vector<std::string> v = {"MG-890", "MG-891", "MG-894", "MG-895"};
    return v;
}

const std::map<std::string, std::vector<std::string>>& configClis() {
    static const std::map<std::string, std::vector<std::string>> m = {
        {"release", {"midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core"}},
        {"core-release", {"midigenesis", "midigenesis_studio_core"}},
        {"fp-fast-probe", {"midigenesis", "midigenesis_ws", "midigenesis_ws_mcp", "midigenesis_studio_core"}}};
    return m;
}

mgh::JsonValue jbool(bool b) {
    mgh::JsonValue v;
    v.kind = mgh::JsonValue::Kind::Bool;
    v.boolean = b;
    return v;
}

mgh::JsonValue jnull() { return mgh::JsonValue(); }

PlantedRepo::PlantedRepo(const fs::path& scratch, const std::string& name) : root_(scratch / name) {
    mgtest::removeTree(root_);
    std::error_code ec;
    fs::create_directories(root_, ec);
    if (git({"init", "-q", "-b", "main"}).exitCode != 0) error_ = "git init failed in " + root_.generic_string();
    for (const auto& kv : std::vector<std::pair<std::string, std::string>>{{"user.name", "planted"},
                                                                          {"user.email", "planted@example.invalid"},
                                                                          {"core.autocrlf", "false"},
                                                                          {"commit.gpgsign", "false"}})
        git({"config", kv.first, kv.second});
}

mgh::RunResult PlantedRepo::git(const std::vector<std::string>& args) const {
    mgh::RunSpec s;
    s.program = "git";
    s.args = {"-C", root_.string()};
    s.args.insert(s.args.end(), args.begin(), args.end());
    s.timeoutSeconds = 120;
    return mgh::run(s);
}

void PlantedRepo::write(const std::string& rel, const std::string& text) const { mgh::writeBytes(root_ / rel, text); }

void PlantedRepo::writeJson(const std::string& rel, const mgh::JsonValue& doc) const { write(rel, pyDumps(doc) + "\n"); }

std::string PlantedRepo::commit(const std::map<std::string, std::string>& files, const std::string& msg) {
    for (const auto& [rel, text] : files) write(rel, text);
    git({"add", "-A"});
    const auto r = git({"commit", "-q", "--allow-empty", "-m", msg});
    if (r.exitCode != 0 && error_.empty()) error_ = "git commit failed: " + r.err;
    return head();
}

std::string PlantedRepo::head() const { return trimmed(git({"rev-parse", "HEAD"}).out); }

std::string PlantedRepo::sideCommit(const std::string& branch) {
    git({"checkout", "-q", "-b", branch});
    const std::string sha = commit({{"docs/" + branch + ".md", "side\n"}}, "side commit");
    git({"checkout", "-q", "main"});
    return sha;
}

std::vector<std::string> preds(int n) {
    std::vector<std::string> v;
    for (int k = 1; k <= n; ++k) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "MG-%03d", 600 + k);
        v.emplace_back(buf);
    }
    return v;
}

mgh::JsonValue ledger(const std::vector<std::string>& ids, const std::map<std::string, std::string>& revisions,
                      const std::map<std::string, std::string>& states, const std::vector<std::string>& extra) {
    mgh::JsonValue feats;
    feats.kind = mgh::JsonValue::Kind::Array;
    std::vector<std::string> all = ids;
    for (const auto& e : extra)
        if (std::find(ids.begin(), ids.end(), e) == ids.end()) all.push_back(e);
    for (const auto& i : all) {
        auto f = jobject();
        f.members["id"] = jstring(i);
        f.members["state"] = jstring(states.count(i) ? states.at(i) : std::string("pass"));
        f.members["source_revision"] = revisions.count(i) ? jstring(revisions.at(i)) : jnull();
        feats.items.push_back(f);
    }
    auto m = jobject();
    m.members["id"] = jstring("MG-769");
    m.members["state"] = jstring("pending");
    m.members["source_revision"] = jnull();
    m.members["predecessors"] = jarray(ids);
    feats.items.push_back(m);
    auto doc = jobject();
    doc.members["schema"] = jstring("planted");
    doc.members["features"] = feats;
    return doc;
}

mgh::JsonValue preconditions(const std::vector<std::string>& ids) {
    mgh::JsonValue list;
    list.kind = mgh::JsonValue::Kind::Array;
    for (const auto& i : ids) {
        auto o = jobject();
        o.members["id"] = jstring(i);
        o.members["why"] = jstring("planted");
        list.items.push_back(o);
    }
    auto doc = jobject();
    doc.members["schema"] = jstring("midigenesis.r6.evidence_build_preconditions.v1");
    doc.members["source"] = jstring("planted");
    doc.members["ids"] = list;
    return doc;
}

mgh::JsonValue parserInputs(const std::string& mc, const std::string& tempo) {
    auto key = jobject();
    key.members["branch"] = jstring("fix/key");
    key.members["decision"] = jstring("merged");
    key.members["merge_commit"] = jstring(mc);
    key.members["commit_checked"] = jstring(mc);
    auto tem = jobject();
    tem.members["branch"] = jstring("fix/tempo");
    tem.members["decision"] = jstring(tempo);
    tem.members["merge_commit"] = tempo == "merged" ? jstring(mc) : jnull();
    tem.members["commit_checked"] = jstring(mc);
    auto doc = jobject();
    doc.members["schema"] = jstring("midigenesis.r6.parser_inputs/1");
    doc.members["prompt_key_parser_fix"] = key;
    doc.members["prompt_tempo_parser_fix"] = tem;
    return doc;
}

mgh::JsonValue config(const std::string& name, const std::string& commit) {
    const bool fast = name == "fp-fast-probe";
    const auto& clis = configClis().at(name);
    auto c = jobject();
    c.members["preset"] = jstring(name == "core-release" ? "windows-msvc-core" : "windows-msvc");
    c.members["named_as"] = jstring(name == "release"        ? "windows-msvc-release"
                                    : name == "core-release" ? "windows-msvc-core-release"
                                                             : "windows-msvc-release with /fp:fast");
    c.members["configure_command"] = jstring("cmake -S src --preset windows-msvc -B trees/" + name);
    c.members["build_command"] = jstring("cmake --build trees/" + name + " --config Release -j 8 --target midigenesis");
    c.members["extra_flags"] = jstring(fast ? "CXXFLAGS=/fp:fast" : "");
    c.members["compile_flags"] = jstring(std::string(fast ? "/fp:fast " : "") + "/DWIN32 /D_WINDOWS /EHsc /O2 /Ob2 /DNDEBUG");
    c.members["build_type"] = jstring("Release");
    c.members["fp_mode"] = jstring(fast ? "fast" : "precise");
    c.members["qt"] = jbool(name != "core-release");
    c.members["compiler"] = jstring(kCompiler);
    c.members["engine_version"] = jstring("midigenesis 0.1.0");
    c.members["clis"] = jarray(clis);
    c.members["bin_dir"] = jstring("out/r6-evidence/" + commit + "/" + name);
    c.members["build_tree"] = jstring("out/r6-evidence/" + commit + "/trees/" + name);
    auto sums = jobject();
    for (const auto& cli : clis) sums.members[cli] = jstring(std::string(64, '0'));
    c.members["binary_sha256"] = sums;
    return c;
}

mgh::JsonValue record(const std::string& commit, std::vector<std::string> checkedIds, const std::string& revision) {
    std::sort(checkedIds.begin(), checkedIds.end());
    auto r = jobject();
    r.members["schema"] = jstring("midigenesis.r6.evidence_build.v1");
    r.members["feature"] = jstring("MG-769");
    r.members["source_commit"] = jstring(commit);
    r.members["recorded_utc"] = jstring("2026-12-06T00:00:00Z");
    r.members["bin_root"] = jstring("out/r6-evidence/" + commit);
    r.members["source_worktree"] = jstring("out/r6-evidence/" + commit + "/src");
    auto fset = jobject();
    fset.members["path"] = jstring("tests/fixtures/r6/manifest.json");
    fset.members["sha256"] = jstring(std::string(64, '1'));
    fset.members["set_sha256"] = jstring(std::string(64, '2'));
    r.members["fixture_set"] = fset;
    r.members["fixture_set_sha256"] = jstring(std::string(64, '2'));
    auto hh = jobject();
    hh.members["path"] = jstring("tests/fixtures/r6/holdout/sealed.sha256");
    hh.members["sha256"] = jstring(std::string(64, '3'));
    r.members["holdout_hash_file"] = hh;
    auto pi = parserInputs(revision);
    auto pr = jobject();
    for (const char* k : {"prompt_key_parser_fix", "prompt_tempo_parser_fix"}) {
        auto o = jobject();
        for (const char* f : {"decision", "merge_commit", "commit_checked"}) o.members[f] = pi.members[k].members[f];
        pr.members[k] = o;
    }
    r.members["parser_inputs"] = pr;
    mgh::JsonValue checked;
    checked.kind = mgh::JsonValue::Kind::Array;
    for (const auto& i : checkedIds) {
        auto o = jobject();
        o.members["id"] = jstring(i);
        o.members["state"] = jstring("pass");
        o.members["revision"] = jstring(revision);
        checked.items.push_back(o);
    }
    r.members["checked"] = checked;
    r.members["supersedes"] = jnull();
    r.members["binary_sha256_note"] = jstring("informational only");
    auto confs = jobject();
    for (const auto& [n, clis] : configClis()) confs.members[n] = config(n, commit);
    r.members["configurations"] = confs;
    return r;
}

}  // namespace hb
