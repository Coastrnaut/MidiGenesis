// test-honesty (CTest governance.r6_test_honesty, MG-835, R6-259, RP-178 lead L7-04): CTest ignores a test's exit
// code when PASS_REGULAR_EXPRESSION is set, so such a test passes on its output line even if its program then fails.
// Every pass-pattern test of the configured suite must therefore carry one reviewed reason in
// tests/r6/end_user_paths/honesty-reasons.json (schema mg.test_honesty/1).
//   mg_repo_check test-honesty --ctest-json FILE [--reasons FILE]
// FILE is the output of `ctest --show-only=json-v1` (tests/r6/end_user_paths/test_honesty.cmake writes it; this program
// starts no process). A reason entry matches by `match` (ECMAScript regex on the whole test name, tried first) or by
// `programs` (program keys: the script after -P for cmake, the first non-option argument for python, otherwise the
// executable file name; case-insensitive).
// Defects (`DEFECT <file>:<line> <text>`, exit 1): a pass-pattern test without a reason, a test matched by two name
// patterns, a program key in two entries, an entry that matches no test (stale), an empty reason, a duplicate or
// missing id, an entry with neither or both of match and programs. Exit 2 when an input cannot be read.
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kReasonsRel = "tests/r6/end_user_paths/honesty-reasons.json";

std::string argValue(const Context& ctx, std::string_view name) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) return ctx.args[i + 1];
    return {};
}

std::string baseName(const std::string& p) {
    const auto pos = p.find_last_of("/\\");
    return pos == std::string::npos ? p : p.substr(pos + 1);
}

// Program key of a CTest command (see the header comment).
std::string programKey(const mg::Json& command) {
    if (!command.isArray() || command.size() == 0) return {};
    const auto& a = command.asArray();
    const std::string exe = asciiLower(baseName(a[0].asString()));
    if (exe.rfind("cmake", 0) == 0) {
        for (std::size_t i = 1; i + 1 < a.size(); ++i)
            if (a[i].asString() == "-P") return asciiLower(baseName(a[i + 1].asString()));
    }
    if (exe.rfind("python", 0) == 0) {
        for (std::size_t i = 1; i < a.size(); ++i) {
            const std::string s = a[i].asString();
            if (!s.empty() && s[0] != '-') return asciiLower(baseName(s));
        }
    }
    return exe;
}

// Comparison key: a program key without a trailing ".exe", so the reasons file (written on Windows with .exe names)
// matches the same runners on Linux and macOS. Both sides already lower-case; messages keep the key as found.
std::string matchKey(std::string key) {
    if (key.size() > 4 && key.compare(key.size() - 4, 4, ".exe") == 0) key.resize(key.size() - 4);
    return key;
}

struct Entry {
    std::string id;
    std::optional<std::regex> match;
    std::string matchText;
    std::vector<std::string> programs;
    int line = 1;
    int hits = 0;
};

int lineOf(const std::string& text, const std::string& needle) {
    const auto pos = text.find(needle);
    if (pos == std::string::npos) return 1;
    int line = 1;
    for (std::size_t i = 0; i < pos; ++i)
        if (text[i] == '\n') ++line;
    return line;
}

int run(const Context& ctx) {
    const std::string ctestArg = argValue(ctx, "--ctest-json");
    if (ctestArg.empty()) {
        std::cout << "test-honesty: --ctest-json FILE is required\n";
        return kExitError;
    }
    const fs::path ctestPath = pathFromUtf8(ctestArg);
    const std::string reasonsArg = argValue(ctx, "--reasons");
    const fs::path reasonsPath = reasonsArg.empty() ? ctx.root / pathFromUtf8(kReasonsRel) : pathFromUtf8(reasonsArg);
    const std::string reasonsShown = reasonsArg.empty() ? std::string(kReasonsRel) : utf8(reasonsPath);

    std::string err;
    const auto ctest = readJson(ctestPath, &err);
    if (!ctest || !(*ctest)["tests"].isArray()) {
        std::cout << "test-honesty: cannot read the CTest list " << utf8(ctestPath) << " " << err << "\n";
        return kExitError;
    }
    const auto reasonsText = readText(reasonsPath);
    const auto reasons = readJson(reasonsPath, &err);
    if (!reasons || !reasonsText || !(*reasons)["reasons"].isArray()) {
        std::cout << "test-honesty: cannot read " << reasonsShown << " " << err << "\n";
        return kExitError;
    }

    Reporter rep;
    std::vector<Entry> entries;
    std::set<std::string> ids;
    std::map<std::string, std::size_t> byProgram;
    for (const auto& r : (*reasons)["reasons"].asArray()) {
        Entry e;
        e.id = r["id"].asString();
        e.line = lineOf(*reasonsText, "\"" + e.id + "\"");
        if (e.id.empty()) rep.defect(reasonsShown, e.line, "reason entry without an id");
        else if (!ids.insert(e.id).second) rep.defect(reasonsShown, e.line, "duplicate reason id '" + e.id + "'");
        if (trim(r["reason"].asString()).empty()) rep.defect(reasonsShown, e.line, "reason '" + e.id + "' has an empty reason");
        const bool hasMatch = r.contains("match"), hasPrograms = r.contains("programs");
        if (hasMatch == hasPrograms) {
            rep.defect(reasonsShown, e.line, "reason '" + e.id + "' needs exactly one of match and programs");
        } else if (hasMatch) {
            e.matchText = r["match"].asString();
            try {
                e.match.emplace(e.matchText, std::regex::ECMAScript);
            } catch (const std::regex_error&) {
                rep.defect(reasonsShown, e.line, "reason '" + e.id + "' has an invalid match pattern");
            }
        } else {
            for (const auto& p : r["programs"].asArray()) {
                const std::string key = asciiLower(p.asString());
                e.programs.push_back(key);
                const auto [it, fresh] = byProgram.emplace(matchKey(key), entries.size());
                if (!fresh)
                    rep.defect(reasonsShown, e.line,
                               "program '" + key + "' is in reasons '" +
                                   (it->second < entries.size() ? entries[it->second].id : e.id) + "' and '" + e.id + "'");
            }
        }
        entries.push_back(std::move(e));
    }

    std::size_t selected = 0;
    for (const auto& t : (*ctest)["tests"].asArray()) {
        bool pattern = false;
        for (const auto& p : t["properties"].asArray())
            pattern = pattern || p["name"].asString() == "PASS_REGULAR_EXPRESSION";
        if (!pattern) continue;
        ++selected;
        const std::string name = t["name"].asString();
        std::vector<std::size_t> named;
        for (std::size_t i = 0; i < entries.size(); ++i)
            if (entries[i].match && std::regex_match(name, *entries[i].match)) named.push_back(i);
        if (named.size() > 1) {
            rep.defect(reasonsShown, entries[named[1]].line,
                       "test '" + name + "' matches reasons '" + entries[named[0]].id + "' and '" + entries[named[1]].id + "'");
            continue;
        }
        if (named.size() == 1) {
            ++entries[named[0]].hits;
            continue;
        }
        const std::string key = programKey(t["command"]);
        const auto it = byProgram.find(matchKey(key));
        if (it == byProgram.end()) {
            rep.defect(reasonsShown, 1,
                       "test '" + name + "' (program '" + key + "') passes on its output pattern alone and has no reason");
            continue;
        }
        ++entries[it->second].hits;
    }
    for (const auto& e : entries)
        if (e.hits == 0) rep.defect(reasonsShown, e.line, "reason '" + e.id + "' matches no pass-pattern test (stale)");

    if (rep.count() == 0)
        std::cout << "test honesty: OK tests=" << selected << " reasons=" << entries.size() << "\n";
    return rep.finish();
}

// ---- self-test ----

std::string testJson(const std::string& name, const std::string& exe, const std::vector<std::string>& args, bool pattern) {
    Json t = Json::object();
    t["name"] = name;
    Json cmd = Json::array();
    cmd.push(exe);
    for (const auto& a : args) cmd.push(a);
    t["command"] = cmd;
    Json props = Json::array();
    if (pattern) {
        Json p = Json::object();
        p["name"] = "PASS_REGULAR_EXPRESSION";
        p["value"] = Json(JsonArray{Json("OK")});
        props.push(p);
    }
    t["properties"] = props;
    return t.dump();
}

Outcome runCase(const std::vector<std::string>& tests, const std::string& reasons) {
    TempTree tree("test_honesty");
    std::string list = "{\"kind\": \"ctestInfo\", \"tests\": [";
    for (std::size_t i = 0; i < tests.size(); ++i) list += (i ? "," : "") + tests[i];
    list += "]}";
    tree.write("ctest.json", list);
    tree.write(kReasonsRel, reasons);
    Context k;
    k.root = tree.root();
    k.args = {"--ctest-json", utf8(tree.root() / "ctest.json")};
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    const std::vector<std::string> base = {
        testJson("core.a", "C:/b/mg_core_tests.exe", {"a"}, true),
        testJson("governance.b", "C:/cmake/bin/cmake.exe", {"-DX=1", "-P", "C:/src/tests/b_check.cmake"}, true),
        testJson("governance.c", "C:/py/python.exe", {"-I", "C:/src/tests/c_check.py", "--all"}, true),
        testJson("cli.d", "C:/b/midigenesis.exe", {"generate"}, false),
    };
    const std::string good = R"({"schema": "mg.test_honesty/1", "reasons": [
      {"id": "runner", "programs": ["MG_CORE_TESTS.EXE"], "reason": "prints OK last"},
      {"id": "scripts", "programs": ["b_check.cmake", "c_check.py"], "reason": "fail first, OK last"}]})";
    {
        const auto o = runCase(base, good);
        c.expect("all-reasoned-passes", o.exit == kExitOk && o.contains("test honesty: OK tests=3 reasons=2"),
                 "three pass-pattern tests with reasons pass; the exit-code test is not selected");
    }
    {
        const std::vector<std::string> posix = {
            testJson("core.a", "/b/mg_core_tests", {"a"}, true),
            testJson("governance.b", "/usr/bin/cmake", {"-DX=1", "-P", "/src/tests/b_check.cmake"}, true),
            testJson("governance.c", "/usr/bin/python3", {"-I", "/src/tests/c_check.py", "--all"}, true),
        };
        const auto o = runCase(posix, good);
        c.expect("posix-runner-matches-exe-reason", o.exit == kExitOk && o.contains("test honesty: OK tests=3 reasons=2"),
                 "a runner without the .exe suffix matches the reason listed with it");
    }
    {
        auto t = base;
        t.push_back(testJson("cli.planted", "C:/b/new_tool.exe", {}, true));
        const auto o = runCase(t, good);
        c.expect("unlisted-program-fails", o.exit == kExitDefects && o.contains("'cli.planted' (program 'new_tool.exe')"),
                 "a pass-pattern test of an unlisted program fails and is named");
    }
    {
        const std::string stale = R"({"reasons": [
          {"id": "runner", "programs": ["mg_core_tests.exe"], "reason": "x"},
          {"id": "scripts", "programs": ["b_check.cmake", "c_check.py"], "reason": "x"},
          {"id": "gone", "programs": ["removed.cmake"], "reason": "x"}]})";
        const auto o = runCase(base, stale);
        c.expect("stale-reason-fails", o.exit == kExitDefects && o.contains("reason 'gone' matches no pass-pattern test"),
                 "a reason that matches no test fails");
    }
    {
        const std::string empty = R"({"reasons": [
          {"id": "runner", "programs": ["mg_core_tests.exe"], "reason": "  "},
          {"id": "scripts", "programs": ["b_check.cmake", "c_check.py"], "reason": "x"}]})";
        const auto o = runCase(base, empty);
        c.expect("empty-reason-fails", o.exit == kExitDefects && o.contains("'runner' has an empty reason"), "an empty reason fails");
    }
    {
        const std::string twice = R"({"reasons": [
          {"id": "runner", "programs": ["mg_core_tests.exe"], "reason": "x"},
          {"id": "scripts", "programs": ["b_check.cmake", "c_check.py"], "reason": "x"},
          {"id": "gov1", "match": "governance\\..*", "reason": "x"},
          {"id": "gov2", "match": "governance\\.b", "reason": "x"}]})";
        const auto o = runCase(base, twice);
        c.expect("double-name-match-fails", o.exit == kExitDefects && o.contains("'governance.b' matches reasons 'gov1' and 'gov2'"),
                 "a test matched by two name patterns fails");
    }
    {
        const std::string dup = R"({"reasons": [
          {"id": "runner", "programs": ["mg_core_tests.exe", "c_check.py"], "reason": "x"},
          {"id": "runner", "programs": ["b_check.cmake", "c_check.py"], "reason": "x"}]})";
        const auto o = runCase(base, dup);
        c.expect("duplicate-program-and-id-fail",
                 o.exit == kExitDefects && o.contains("program 'c_check.py' is in reasons") && o.contains("duplicate reason id 'runner'"),
                 "a program in two entries and a duplicate id fail");
    }
    {
        const std::string named = R"({"reasons": [
          {"id": "runner", "programs": ["mg_core_tests.exe"], "reason": "x"},
          {"id": "b-only", "match": "governance\\.b", "reason": "x"},
          {"id": "c-script", "programs": ["c_check.py"], "reason": "x"},
          {"id": "both", "match": "x", "programs": ["y"], "reason": "x"}]})";
        const auto o = runCase(base, named);
        c.expect("name-pattern-first-and-shape",
                 o.exit == kExitDefects && o.contains("'both' needs exactly one of match and programs") &&
                     !o.contains("'governance.b' (program"),
                 "a name pattern covers its test before program keys; an entry with both forms fails");
    }
    {
        const auto o = runCase(base, "{");
        c.expect("unreadable-reasons-exit-2", o.exit == kExitError, "an unreadable reasons file is an error");
    }
}

}  // namespace

MG_REPO_CHECK(test_honesty, "test-honesty", "MG-835: every pass-pattern CTest test has a reviewed reason", run, selfTest);

}  // namespace mg::repo_check
