// windows-only-labels (CTest governance.r7_windows_only_labels, MG-992, Round 7 L4): Windows-only tests carry the
// `windows_only` label and a named reason (test property MG_SKIP_REASON), run unchanged on Windows and are disabled
// (reported "Not Run (Disabled)", never passed) everywhere else. tests/windows_only.cmake is the one registry.
//   mg_repo_check windows-only-labels --ctest-json FILE --registry FILE --platform windows|posix
// FILE is the output of `ctest --show-only=json-v1` (tests/governance/r7/windows_only_labels_test.cmake writes it; this
// program starts no process). The registry file is <build>/windows_only/registry.tsv (`<name>\t<reason>\t<present>`).
// Defects (`DEFECT <file>:<line> <text>`, exit 1): the label without a reason, a reason without the label, a reason
// shorter than 10 characters, a windows_only test disabled on Windows, a windows_only test not disabled off Windows,
// and on Windows a registry name that is not a registered windows_only test (stale). Exit 2 for unreadable input or a
// missing or invalid argument.
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr std::size_t kMinReason = 10;

std::string argValue(const Context& ctx, std::string_view name) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) return ctx.args[i + 1];
    return {};
}

struct TestInfo {
    std::string name;
    bool label = false;
    bool hasReason = false;
    std::string reason;
    bool disabled = false;
};

TestInfo readTest(const mg::Json& t) {
    TestInfo info;
    info.name = t["name"].asString();
    if (!t["properties"].isArray()) return info;
    for (const auto& p : t["properties"].asArray()) {
        const std::string n = p["name"].asString();
        const auto& v = p["value"];
        if (n == "LABELS") {
            if (v.isArray()) {
                for (const auto& l : v.asArray())
                    info.label = info.label || l.asString() == "windows_only";
            } else {
                info.label = v.asString() == "windows_only";
            }
        } else if (n == "MG_SKIP_REASON") {
            info.hasReason = true;
            info.reason = v.isArray() ? std::string() : v.asString();  // a list value means a split (invalid) reason
        } else if (n == "DISABLED") {
            info.disabled = v.isBool() ? v.asBool() : (v.isString() && (v.asString() == "ON" || v.asString() == "TRUE"));
        }
    }
    return info;
}

int run(const Context& ctx) {
    const std::string ctestArg = argValue(ctx, "--ctest-json");
    const std::string registryArg = argValue(ctx, "--registry");
    const std::string platform = argValue(ctx, "--platform");
    if (ctestArg.empty() || registryArg.empty() || (platform != "windows" && platform != "posix")) {
        std::cout << "windows-only-labels: --ctest-json FILE --registry FILE --platform windows|posix are required\n";
        return kExitError;
    }
    const bool windows = platform == "windows";
    std::string err;
    const auto ctest = readJson(pathFromUtf8(ctestArg), &err);
    if (!ctest || !(*ctest)["tests"].isArray()) {
        std::cout << "windows-only-labels: cannot read the CTest list " << ctestArg << " " << err << "\n";
        return kExitError;
    }
    const auto registryText = readText(pathFromUtf8(registryArg));
    if (!registryText) {
        std::cout << "windows-only-labels: cannot read the registry " << registryArg << "\n";
        return kExitError;
    }

    // Off Windows only: some CTest versions leave custom properties of DISABLED tests out of the JSON listing, so a
    // labelled test without MG_SKIP_REASON there takes its reason from the registry row written by the same
    // mg_windows_only_tests call. On Windows the JSON listing stays the only source (verdicts unchanged).
    std::map<std::string, std::string> registryReason;
    for (const auto& row : splitLines(*registryText)) {
        const auto tab = row.find('\t');
        if (tab == std::string::npos) continue;
        const auto tab2 = row.find('\t', tab + 1);
        registryReason[row.substr(0, tab)] = row.substr(tab + 1, tab2 == std::string::npos ? std::string::npos : tab2 - tab - 1);
    }

    Reporter rep;
    const std::string listShown = "ctest --show-only=json-v1";
    std::set<std::string> labelled;
    std::size_t total = 0;
    for (const auto& t : (*ctest)["tests"].asArray()) {
        ++total;
        TestInfo info = readTest(t);
        if (!windows && info.label && !info.hasReason) {
            const auto it = registryReason.find(info.name);
            if (it != registryReason.end()) {
                info.hasReason = true;
                info.reason = it->second;
            }
        }
        if (info.label) labelled.insert(info.name);
        if (info.label && !info.hasReason)
            rep.defect(listShown, 1, "test '" + info.name + "' has the windows_only label but no MG_SKIP_REASON");
        if (!info.label && info.hasReason)
            rep.defect(listShown, 1, "test '" + info.name + "' has MG_SKIP_REASON but not the windows_only label");
        if (info.hasReason && trim(info.reason).size() < kMinReason)
            rep.defect(listShown, 1, "test '" + info.name + "' has a skip reason shorter than 10 characters");
        if (info.label && windows && info.disabled)
            rep.defect(listShown, 1, "test '" + info.name + "' is windows_only and disabled on Windows");
        if (info.label && !windows && !info.disabled)
            rep.defect(listShown, 1, "test '" + info.name + "' is windows_only and not disabled off Windows");
    }

    int line = 0;
    for (const auto& row : splitLines(*registryText)) {
        ++line;
        if (trim(row).empty()) continue;
        const auto tab = row.find('\t');
        const std::string name = row.substr(0, tab);
        if (windows && !labelled.count(name))
            rep.defect(registryArg, line, "registry name '" + name + "' is not a registered windows_only test (stale)");
    }

    if (rep.count() == 0)
        std::cout << "windows only labels: OK tests=" << total << " windows_only=" << labelled.size()
                  << " platform=" << platform << "\n";
    return rep.finish();
}

// ---- self-test ----

std::string testJson(const std::string& name, bool label, const char* reason, bool disabled) {
    Json t = Json::object();
    t["name"] = name;
    Json props = Json::array();
    if (label) {
        Json p = Json::object();
        p["name"] = "LABELS";
        p["value"] = Json(JsonArray{Json("governance"), Json("windows_only")});
        props.push(p);
    }
    if (reason) {
        Json p = Json::object();
        p["name"] = "MG_SKIP_REASON";
        p["value"] = std::string(reason);
        props.push(p);
    }
    if (disabled) {
        Json p = Json::object();
        p["name"] = "DISABLED";
        p["value"] = true;
        props.push(p);
    }
    t["properties"] = props;
    return t.dump();
}

Outcome runCase(const std::vector<std::string>& tests, const std::string& registry, const std::string& platform) {
    TempTree tree("windows_only_labels");
    std::string list = "{\"kind\": \"ctestInfo\", \"tests\": [";
    for (std::size_t i = 0; i < tests.size(); ++i) list += (i ? "," : "") + tests[i];
    list += "]}";
    tree.write("ctest.json", list);
    tree.write("registry.tsv", registry);
    Context k;
    k.root = tree.root();
    k.args = {"--ctest-json", utf8(tree.root() / "ctest.json"), "--registry", utf8(tree.root() / "registry.tsv"),
              "--platform", platform};
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    const char* reason = "Windows DPAPI transcript encryption";
    const std::string plain = testJson("core.plain", false, nullptr, false);
    const std::string reg = "gov.win\tWindows DPAPI transcript encryption\t1\n";
    {
        const auto w = runCase({plain, testJson("gov.win", true, reason, false)}, reg, "windows");
        const auto p = runCase({plain, testJson("gov.win", true, reason, true)}, reg, "posix");
        c.expect("clean-listings-pass", w.exit == kExitOk && p.exit == kExitOk && w.contains("windows_only=1"),
                 "an enabled entry on Windows and a disabled entry off Windows pass");
    }
    {
        const auto o = runCase({plain, testJson("gov.win", true, nullptr, false)}, reg, "windows");
        c.expect("label-without-reason-fails",
                 o.exit == kExitDefects && o.contains("'gov.win' has the windows_only label but no MG_SKIP_REASON"));
    }
    {
        const auto p = runCase({plain, testJson("gov.win", true, nullptr, true)}, reg, "posix");
        const auto q = runCase({plain, testJson("gov.win", true, nullptr, true)}, "gov.win\tshort\t1\n", "posix");
        const auto u = runCase({plain, testJson("gov.win", true, nullptr, true)}, "other\tWindows facility elsewhere\t0\n",
                               "posix");
        c.expect("posix-reason-from-registry",
                 p.exit == kExitOk && q.exit == kExitDefects && q.contains("skip reason shorter than 10 characters") &&
                     u.exit == kExitDefects && u.contains("'gov.win' has the windows_only label but no MG_SKIP_REASON"),
                 "off Windows a reason missing from the JSON listing comes from the registry row, still length-checked");
    }
    {
        const auto o = runCase({testJson("core.plain", false, reason, false), testJson("gov.win", true, reason, false)},
                               reg, "windows");
        c.expect("reason-without-label-fails",
                 o.exit == kExitDefects && o.contains("'core.plain' has MG_SKIP_REASON but not the windows_only label"));
    }
    {
        const auto o = runCase({plain, testJson("gov.win", true, reason, true)}, reg, "windows");
        c.expect("disabled-on-windows-fails",
                 o.exit == kExitDefects && o.contains("'gov.win' is windows_only and disabled on Windows"));
    }
    {
        const auto o = runCase({plain, testJson("gov.win", true, reason, false)}, reg, "posix");
        c.expect("enabled-off-windows-fails",
                 o.exit == kExitDefects && o.contains("'gov.win' is windows_only and not disabled off Windows"));
    }
    {
        const auto o = runCase({plain, testJson("gov.win", true, reason, false)}, reg + "gov.gone\tWindows facility gone\t0\n",
                               "windows");
        const auto p = runCase({plain, testJson("gov.win", true, reason, true)}, reg + "gov.gone\tWindows facility gone\t0\n",
                               "posix");
        c.expect("stale-registry-name-fails-on-windows",
                 o.exit == kExitDefects && o.contains("registry name 'gov.gone' is not a registered windows_only test (stale)") &&
                     p.exit == kExitOk,
                 "a name absent on the Windows listing is stale; off Windows it may be absent");
    }
    {
        const auto o = runCase({plain, testJson("gov.win", true, "short", false)}, reg, "windows");
        c.expect("short-reason-fails", o.exit == kExitDefects && o.contains("skip reason shorter than 10 characters"));
    }
    {
        const auto o = runCase({plain}, reg, "solaris");
        c.expect("bad-platform-exit-2", o.exit == kExitError);
    }
}

}  // namespace

MG_REPO_CHECK(windows_only_labels, "windows-only-labels",
              "MG-992: Windows-only tests carry the windows_only label and a reason, disabled off Windows", run, selfTest);

}  // namespace mg::repo_check
