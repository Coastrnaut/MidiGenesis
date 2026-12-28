// own-consent-store (CTest governance.own_consent_store, MG-4365): every configured CTest test has a consent store and studio
// settings of its own inside the build folder, so no test reads or writes the consents of the person whose computer it runs
// on. No other test has either of them in the same folder: the withdrawals lie beside the store, and those of one test would
// cover the consents of the other. tests/CMakeLists.txt sets both on every test at the end of its directory; a test that it
// misses is found here.
//   mg_repo_check own-consent-store --ctest-json FILE --build-dir DIR
// FILE is the output of `ctest --show-only=json-v1` (tests/governance/own_consent_store.cmake writes it). There is no list of
// exceptions. Defects (`DEFECT <file>:1 <text>`, exit 1), for each of the two variables: a test without it, a test whose last
// entry (CTest applies them in order) is not a place inside DIR, a test whose place lies in the folder of another test's, and
// a test that changes it through ENVIRONMENT_MODIFICATION.
// A test that gives a program an environment made up by itself is not seen here.
// Exit 2 when the list can't be read or lists no tests.
#include <iostream>
#include <map>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kPlaces[] = {"MIDIGENESIS_CONSENT_STORE", "MIDIGENESIS_STUDIO_SETTINGS"};

// The value when the entry `NAME=value` names the variable, in any case (Windows makes no difference).
std::optional<std::string> valueOf(const std::string& entry, const std::string& name) {
    if (entry.size() <= name.size() || entry[name.size()] != '=' || asciiLower(entry.substr(0, name.size())) != asciiLower(name)) return std::nullopt;
    return entry.substr(name.size() + 1);
}

bool inside(const std::string& place, const std::string& folder) {
    const fs::path p = pathFromUtf8(place).lexically_normal();
    const fs::path rel = p.lexically_relative(pathFromUtf8(folder).lexically_normal());
    return p.is_absolute() && !rel.empty() && *rel.begin() != ".." && rel != ".";
}

int run(const Context& ctx) {
    const std::string ctestArg = optionValue(ctx, "--ctest-json"), buildDir = optionValue(ctx, "--build-dir");
    if (ctestArg.empty() || buildDir.empty()) {
        std::cout << "own-consent-store: --ctest-json FILE and --build-dir DIR are required\n";
        return kExitError;
    }
    const fs::path ctestPath = pathFromUtf8(ctestArg);
    std::string err;
    const auto ctest = readCtestListing(ctestPath, &err);
    if (!ctest || (*ctest)["tests"].asArray().empty()) {
        std::cout << "own-consent-store: cannot read the CTest list (or it lists no tests) " << utf8(ctestPath) << " " << err << "\n";
        return kExitError;
    }
    Reporter rep;
    const std::string shown = utf8(ctestPath);
    std::size_t n = 0;
    std::map<std::string, std::string> owners;  // folder, its first test
    for (const auto& t : (*ctest)["tests"].asArray()) {
        ++n;
        const std::string testName = t["name"].asString(), test = "test '" + testName + "' ";
        for (const std::string name : kPlaces) {
            std::optional<std::string> last;
            for (const auto& e : ctestEntries(t, "ENVIRONMENT"))
                if (auto v = valueOf(e, name)) last = v;
            if (!last) rep.defect(shown, 1, test + "runs without " + name + " (it could use the person's own consents)");
            else if (!inside(*last, buildDir)) rep.defect(shown, 1, test + "has " + name + "=" + *last + ", which is not inside the build folder");
            else if (const auto [owner, first] = owners.emplace(asciiLower(utf8(pathFromUtf8(*last).lexically_normal().parent_path())), testName);
                     !first && owner->second != testName)
                rep.defect(shown, 1, test + "has " + name + "=" + *last + " in the folder of test '" + owner->second + "' (they would share their withdrawals)");
            for (const auto& e : ctestEntries(t, "ENVIRONMENT_MODIFICATION"))
                if (valueOf(e, name)) rep.defect(shown, 1, test + "changes " + name + " through ENVIRONMENT_MODIFICATION (" + e + ")");
        }
    }
    if (rep.count() == 0) std::cout << "own consent store: OK tests=" << n << "\n";
    return rep.finish();
}

// ---- self-test ----

void selfTest(Cases& c, const Context&) {
    TempTree tree("own_consent_store");
    const std::string build = utf8(tree.root() / "build");
    const std::string store = "MIDIGENESIS_CONSENT_STORE=" + build + "/tests/a/consent-store.json";
    const std::string settings = "MIDIGENESIS_STUDIO_SETTINGS=" + build + "/tests/a/studio-settings.ini";
    // One test with these entries beside a good one, which has the folder tests/good.
    const auto check = [&](const std::vector<std::string>& env, const std::vector<std::string>& modification = {}) {
        Json list = Json::object();
        list["kind"] = "ctestInfo";
        Json tests = Json::array();
        const auto add = [&](const char* name, const std::vector<std::string>& e, const std::vector<std::string>& m) {
            Json t = Json::object();
            t["name"] = name;
            Json props = Json::array();
            for (const auto& [property, entries] : {std::pair("ENVIRONMENT", e), std::pair("ENVIRONMENT_MODIFICATION", m)}) {
                Json p = Json::object();
                p["name"] = property;
                Json v = Json::array();
                for (const auto& x : entries) v.push(Json(x));
                p["value"] = v;
                props.push(p);
            }
            t["properties"] = props;
            tests.push(t);
        };
        add("core.good", {"PATH=x", "MIDIGENESIS_CONSENT_STORE=" + build + "/tests/good/consent-store.json", "MIDIGENESIS_STUDIO_SETTINGS=" + build + "/tests/good/studio-settings.ini"}, {});
        add("cli.planted", env, modification);
        list["tests"] = tests;
        tree.write("ctest.json", list.dump());
        Context k;
        k.root = tree.root();
        k.args = {"--ctest-json", utf8(tree.root() / "ctest.json"), "--build-dir", build};
        return runCaptured(&run, k);
    };
    {
        const auto o = check({store, settings}, {"PATH=path_list_prepend:x"});
        c.expect("own-places-pass", o.exit == kExitOk && o.contains("own consent store: OK tests=2"), "both places inside the build folder");
    }
    for (const std::string& place : {"MIDIGENESIS_CONSENT_STORE=" + build + "/tests/good/a.json", "MIDIGENESIS_CONSENT_STORE=" + build + "/tests/a/../good/consent-store.json",
                                     "MIDIGENESIS_STUDIO_SETTINGS=" + build + "/tests/good/a.ini"}) {
        const auto o = check({store, settings, place});
        c.expect("shared-folder-fails " + place.substr(0, place.find('=')), o.exit == kExitDefects && o.contains("'cli.planted' has " + place.substr(0, place.find('='))) &&
                                                                                  o.contains("in the folder of test 'core.good'"),
                 "a file of its own in another test's folder fails: the withdrawals would be shared");
    }
    {
        const auto o = check({"PATH=x"});
        c.expect("missing-fails", o.exit == kExitDefects && o.contains("'cli.planted' runs without MIDIGENESIS_CONSENT_STORE") &&
                                      o.contains("'cli.planted' runs without MIDIGENESIS_STUDIO_SETTINGS") && !o.contains("'core.good'"),
                 "a test without them is named, the good one is not");
    }
    const std::vector<std::string> bad = {"MIDIGENESIS_CONSENT_STORE=", "MIDIGENESIS_CONSENT_STORE=consent-store.json",
                                          "MIDIGENESIS_CONSENT_STORE=" + utf8(tree.root() / "home" / "consent-store.json"),
                                          "MIDIGENESIS_CONSENT_STORE=" + build + "/../home/consent-store.json", "midigenesis_consent_store=" + build + "2/a.json"};
    for (const auto& entry : bad) {
        const auto o = check({store, settings, entry});
        c.expect("outside-fails " + entry.substr(0, 40), o.exit == kExitDefects && o.contains("'cli.planted' has MIDIGENESIS_CONSENT_STORE="),
                 "a later entry that is empty, relative or outside the build folder fails");
    }
    {
        const auto o = check({store, settings}, {"MIDIGENESIS_CONSENT_STORE=unset:"});
        c.expect("modification-fails", o.exit == kExitDefects && o.contains("'cli.planted' changes MIDIGENESIS_CONSENT_STORE through ENVIRONMENT_MODIFICATION"),
                 "taking the place away through the second list fails");
    }
}

}  // namespace

MG_REPO_CHECK(own_consent_store, "own-consent-store", "MG-4365: every CTest test has its own consent store and studio settings", run, selfTest);

}  // namespace mg::repo_check
