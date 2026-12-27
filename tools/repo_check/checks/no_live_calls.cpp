// no-live-calls (CTest governance.no_live_calls_env, MG-3774): every configured CTest test runs with
// MG_NO_LIVE_CALLS=1, so no test can reach a live model (the Claude Code program, the Claude API, compatible HTTPS or a
// local LM Studio server). The top-level CMakeLists.txt sets it on every test; this check reads the configured list.
//   mg_repo_check no-live-calls --ctest-json FILE
// FILE is the output of `ctest --show-only=json-v1` (tests/governance/no_live_calls/no_live_calls.cmake writes it; this
// program starts no process). There is no exception list: planted stand-ins are recognised by the guard itself.
// Defects (`DEFECT <file>:1 <text>`, exit 1): a test whose ENVIRONMENT property lacks MG_NO_LIVE_CALLS=1, or whose
// last MG_NO_LIVE_CALLS entry has another value (CTest applies the entries in order, so the last one counts).
// MG-4742: also a test whose ENVIRONMENT_MODIFICATION names the variable, whatever the operation (CTest applies that list
// after ENVIRONMENT, so `MG_NO_LIVE_CALLS=unset:` drops the switch), and either list naming it in another case (Windows
// treats that as the same variable).
// Exit 2 when the list cannot be read or lists no tests.
#include <cctype>
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kName = "MG_NO_LIVE_CALLS=";

// The entries of a test's list property ENVIRONMENT or ENVIRONMENT_MODIFICATION.
std::vector<std::string> entriesOf(const Json& test, const std::string& property) {
    std::vector<std::string> entries;
    for (const auto& p : test["properties"].asArray()) {
        if (p["name"].asString() != property) continue;
        const Json& v = p["value"];
        if (v.isArray()) {
            for (const auto& e : v.asArray()) entries.push_back(e.asString());
        } else {
            entries.push_back(v.asString());
        }
    }
    return entries;
}

// True when the entry `NAME=...` names the variable, in any case.
bool namesSwitch(const std::string& entry) {
    const std::string name = kName;
    if (entry.size() < name.size()) return false;
    for (std::size_t i = 0; i < name.size(); ++i)
        if (std::toupper(static_cast<unsigned char>(entry[i])) != name[i]) return false;
    return true;
}

// The value of the last MG_NO_LIVE_CALLS entry of a test's ENVIRONMENT property, or nullopt when there is none.
std::optional<std::string> lastSwitchValue(const Json& test) {
    std::optional<std::string> value;
    for (const auto& e : entriesOf(test, "ENVIRONMENT"))
        if (e.rfind(kName, 0) == 0) value = e.substr(std::string(kName).size());
    return value;
}

int run(const Context& ctx) {
    const std::string ctestArg = optionValue(ctx, "--ctest-json");
    if (ctestArg.empty()) {
        std::cout << "no-live-calls: --ctest-json FILE is required\n";
        return kExitError;
    }
    const fs::path ctestPath = pathFromUtf8(ctestArg);
    std::string err;
    const auto ctest = readCtestListing(ctestPath, &err);
    if (!ctest || !(*ctest)["tests"].isArray() || (*ctest)["tests"].asArray().empty()) {
        std::cout << "no-live-calls: cannot read the CTest list (or it lists no tests) " << utf8(ctestPath) << " " << err << "\n";
        return kExitError;
    }
    Reporter rep;
    const std::string shown = utf8(ctestPath);
    std::size_t n = 0;
    for (const auto& t : (*ctest)["tests"].asArray()) {
        ++n;
        const std::string name = t["name"].asString();
        const auto v = lastSwitchValue(t);
        if (!v) rep.defect(shown, 1, "test '" + name + "' runs without MG_NO_LIVE_CALLS=1 (it could reach a live model)");
        else if (*v != "1")
            rep.defect(shown, 1, "test '" + name + "' sets MG_NO_LIVE_CALLS=" + *v + "; every test runs with MG_NO_LIVE_CALLS=1");
        for (const auto& e : entriesOf(t, "ENVIRONMENT"))
            if (namesSwitch(e) && e.rfind(kName, 0) != 0)
                rep.defect(shown, 1, "test '" + name + "' sets the variable in another case (" + e + "); every test runs with MG_NO_LIVE_CALLS=1");
        for (const auto& e : entriesOf(t, "ENVIRONMENT_MODIFICATION"))
            if (namesSwitch(e))
                rep.defect(shown, 1, "test '" + name + "' changes MG_NO_LIVE_CALLS through ENVIRONMENT_MODIFICATION (" + e +
                                         "); every test runs with MG_NO_LIVE_CALLS=1");
    }
    if (rep.count() == 0) std::cout << "no live calls: OK tests=" << n << "\n";
    return rep.finish();
}

// ---- self-test ----

std::string testJson(const std::string& name, const std::vector<std::string>& env, bool asString = false,
                     const std::vector<std::string>& modification = {}) {
    Json t = Json::object();
    t["name"] = name;
    Json cmd = Json::array();
    cmd.push("C:/b/mg_core_tests.exe");
    t["command"] = cmd;
    Json props = Json::array();
    if (!env.empty()) {
        Json p = Json::object();
        p["name"] = "ENVIRONMENT";
        if (asString) {
            p["value"] = Json(env.front());
        } else {
            Json v = Json::array();
            for (const auto& e : env) v.push(e);
            p["value"] = v;
        }
        props.push(p);
    }
    if (!modification.empty()) {
        Json p = Json::object();
        p["name"] = "ENVIRONMENT_MODIFICATION";
        Json v = Json::array();
        for (const auto& e : modification) v.push(e);
        p["value"] = v;
        props.push(p);
    }
    t["properties"] = props;
    return t.dump();
}

Outcome runCase(const std::vector<std::string>& tests) {
    TempTree tree("no_live_calls");
    std::string list = "{\"kind\": \"ctestInfo\", \"tests\": [";
    for (std::size_t i = 0; i < tests.size(); ++i) list += (i ? "," : "") + tests[i];
    list += "]}";
    tree.write("ctest.json", list);
    Context k;
    k.root = tree.root();
    k.args = {"--ctest-json", utf8(tree.root() / "ctest.json")};
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    const std::vector<std::string> good = {
        testJson("core.a", {"PATH=x", "MG_NO_LIVE_CALLS=1"}),
        testJson("core.b", {"MG_NO_LIVE_CALLS=1"}, true),
    };
    {
        const auto o = runCase(good);
        c.expect("all-guarded-passes", o.exit == kExitOk && o.contains("no live calls: OK tests=2"), "every test carries the switch");
    }
    {
        auto t = good;
        t.push_back(testJson("cli.planted_unguarded", {"PATH=x"}));
        t.push_back(testJson("cli.planted_no_env", {}));
        const auto o = runCase(t);
        c.expect("unguarded-fails", o.exit == kExitDefects && o.contains("'cli.planted_unguarded' runs without") &&
                                        o.contains("'cli.planted_no_env' runs without"),
                 "a test without the switch fails and is named");
    }
    {
        auto t = good;
        t.push_back(testJson("cli.planted_off", {"MG_NO_LIVE_CALLS=1", "MG_NO_LIVE_CALLS=0"}));
        const auto o = runCase(t);
        c.expect("last-value-counts", o.exit == kExitDefects && o.contains("'cli.planted_off' sets MG_NO_LIVE_CALLS=0"),
                 "a later entry turning the switch off fails");
    }
    for (const std::string entry : {"MG_NO_LIVE_CALLS=unset:", "MG_NO_LIVE_CALLS=set:0", "MG_NO_LIVE_CALLS=set:1", "MG_NO_LIVE_CALLS=reset:",
                                    "MG_NO_LIVE_CALLS=string_append:x", "mg_no_live_calls=unset:"}) {
        auto t = good;
        t.push_back(testJson("cli.planted_change", {"MG_NO_LIVE_CALLS=1"}, false, {"PATH=path_list_prepend:x", entry}));
        const auto o = runCase(t);
        c.expect("modification-fails " + entry,
                 o.exit == kExitDefects && o.contains("'cli.planted_change' changes MG_NO_LIVE_CALLS through ENVIRONMENT_MODIFICATION (" + entry + ")"),
                 "a change through the second list fails and names the test and the entry");
    }
    {
        auto t = good;
        t.push_back(testJson("cli.other_changes", {"MG_NO_LIVE_CALLS=1"}, false, {"PATH=path_list_prepend:x", "MG_NO_LIVE_CALLS_X=unset:"}));
        const auto o = runCase(t);
        c.expect("other-modification-passes", o.exit == kExitOk && o.contains("no live calls: OK tests=3"), "changes to other variables pass");
    }
    {
        auto t = good;
        t.push_back(testJson("cli.planted_case", {"MG_NO_LIVE_CALLS=1", "mg_no_live_calls=0"}));
        const auto o = runCase(t);
        c.expect("other-case-fails", o.exit == kExitDefects && o.contains("'cli.planted_case' sets the variable in another case"),
                 "the variable written in another case fails");
    }
    {
        const auto o = runCase({});
        c.expect("empty-list-exit-2", o.exit == kExitError, "an empty test list is an error");
    }
}

}  // namespace

MG_REPO_CHECK(no_live_calls, "no-live-calls", "MG-3774: every CTest test runs with MG_NO_LIVE_CALLS=1", run, selfTest);

}  // namespace mg::repo_check
