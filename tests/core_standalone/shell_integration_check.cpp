// Qt-free shell integration check (MG-406): links only mg_core; runs in every preset.
// - startup choice table (10 command lines): no flag, both flag forms, both names, case, last wins, unknown name,
//   missing value, unrelated arguments; the unknown message names the value and both accepted names;
// - preference table: shared groups, per-shell keys, exact key before prefix, unknown key, no duplicate keys;
// - dock arrangement key per shell; parity report counting and summary.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/shell/integration.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

static_assert(kDefaultShell == (kStudio2IsDefault ? kStudio2Shell : kClassicShell));
static_assert(kClassicShell != kStudio2Shell);

MG_TEST_MAIN(shell_integration_check) {
    // ---- startup choice ----
    struct Row {
        std::vector<std::string> args;
        std::string_view shell;
        bool fromFlag;
        bool unknown;
        std::string requested;
    };
    const std::vector<Row> table = {
        {{}, kDefaultShell, false, false, ""},
        {{"--shell=classic"}, kClassicShell, true, false, ""},
        {{"--shell", "classic"}, kClassicShell, true, false, ""},
        {{"--shell=studio2"}, kStudio2Shell, true, false, ""},
        {{"--shell", "studio2"}, kStudio2Shell, true, false, ""},
        {{"--shell=CLASSIC"}, kClassicShell, true, false, ""},
        {{"--shell=classic", "--shell=studio2"}, kStudio2Shell, true, false, ""},
        {{"--shell=foo"}, kDefaultShell, false, true, "foo"},
        {{"--shell"}, kDefaultShell, false, true, ""},
        {{"--workspace", "song.mgworkspace", "--smoke-test"}, kDefaultShell, false, false, ""},
    };
    for (const auto& r : table) {
        const ShellChoice c = chooseShell(r.args);
        CHECK(c.shell == r.shell);
        CHECK(c.fromFlag == r.fromFlag);
        CHECK(c.unknown == r.unknown);
        CHECK(c.requested == r.requested);
        CHECK(unknownShellMessage(c).empty() == !r.unknown);
    }
    const std::string msg = unknownShellMessage(chooseShell({"--shell=foo"}));
    CHECK(msg.find("foo") != std::string::npos);
    CHECK(msg.find("classic") != std::string::npos && msg.find("studio2") != std::string::npos);
    // a later recognised flag clears an earlier unknown one
    CHECK(!chooseShell({"--shell=foo", "--shell=classic"}).unknown);

    // ---- preferences ----
    const auto& rules = preferenceRules();
    CHECK(rules.size() >= 9);
    std::set<std::string_view> keys;
    for (const auto& p : rules) {
        CHECK(!p.key.empty() && !p.note.empty());
        CHECK(keys.insert(p.key).second);
    }
    for (std::string_view shared : {"keymap/actionSave", "ui/theme", "ui/reducedMotion", "ui/followPlayhead", "midi/outputDevice",
                                    "export/assistant/folder", "window/geometry"}) {
        const PreferenceRule* p = preferenceRule(shared);
        CHECK(p && p->shared);
    }
    for (std::string_view own : {"window/state", "window/studio2/state", "shell/workspace", "shell/fold/edit/simple"}) {
        const PreferenceRule* p = preferenceRule(own);
        CHECK(p && !p->shared);
    }
    CHECK(preferenceRule("nothing/here") == nullptr);
    CHECK(preferenceRule("window/studio2/state")->key == "window/studio2/state");  // exact key before a prefix

    // ---- dock arrangement key ----
    CHECK(dockStateKey(kClassicShell) == "window/state");
    CHECK(dockStateKey(kStudio2Shell) == "window/studio2/state");
    CHECK(dockStateKey("other") == "window/state");

    // ---- parity report ----
    CHECK(reachId(Reach::SameMenuCommand) == "same-menu-command");
    CHECK(reachId(Reach::MergedDock) == "merged-dock");
    CHECK(reachId(Reach::SameDock) == "same-dock");
    CHECK(reachId(Reach::Missing) == "missing");
    ParityReport rep;
    CHECK(!rep.passes());  // empty: nothing compared
    rep.rows.push_back({"actionSave", "action", Reach::SameMenuCommand, "File > Save", false});
    rep.rows.push_back({"dockQuality", "dock", Reach::MergedDock, "dockAnalysisMerged > Quality", false});
    CHECK(rep.passes());
    CHECK(rep.summary() == "parity: 2 objects (1 commands, 1 docks), 0 missing, 0 key differences");
    rep.rows.push_back({"actionX", "action", Reach::Missing, "", false});
    CHECK(rep.missing() == 1 && !rep.passes());
    rep.rows.back() = {"actionX", "action", Reach::SameMenuCommand, "Edit > X", true};
    CHECK(rep.keyDifferences() == 1 && !rep.passes());

    std::puts("shell_integration_check: OK");
    return 0;
}
