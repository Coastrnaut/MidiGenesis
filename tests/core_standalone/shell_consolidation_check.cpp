// Qt-free dock consolidation table check (MG-399): links only mg_core; runs in every preset.
// Acceptance: preserve capabilities, commands and advanced diagnostics without duplicate paths (studio half:
// test_dock_consolidation). Here: every old dock maps to an existing merged tab with a unique command; the studio2
// catalog lists the merged docks and none of the old ones; every Professional layout union still covers the catalog;
// hidden duplicates name a parity test, kept look-alikes name a reason; redirectFor.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/consolidation.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

MG_TEST_MAIN(shell_consolidation_check) {
    std::set<std::string> commands, olds;
    for (const auto& c : consolidatedDocks()) {
        const MergedPanel* panel = nullptr;
        for (const auto& p : mergedPanels())
            if (p.dock == c.mergedDock) panel = &p;
        CHECK(panel != nullptr);
        bool tab = false;
        for (const auto& t : panel->tabs) tab |= t.id == c.tab;
        CHECK(tab);
        CHECK(commands.insert(std::string(c.showCommand)).second);
        CHECK(olds.insert(std::string(c.oldDock)).second);
        CHECK(findPanel(c.oldDock) == nullptr);   // never in the studio2 catalog
        CHECK(redirectFor(c.oldDock).has_value() && redirectFor(c.oldDock)->tab == c.tab);
    }
    CHECK(consolidatedDocks().size() == 4);
    for (const auto& p : mergedPanels()) {
        const PanelInfo* info = findPanel(p.dock);
        CHECK(info != nullptr && info->label == p.label && info->shellOnly);
        CHECK(p.tabs.size() == 2);
    }
    CHECK(!redirectFor("dockTracks").has_value() && !isConsolidatedDock("dockTracks") && isConsolidatedDock("dockModels"));
    // Professional union covers the catalog (no panel lost by the merge); MG-596: or the panel is anchored only in the Panels tab
    std::set<std::string> uni;
    for (Workspace w : kWorkspaces)
        for (auto d : defaultPanels(w, Level::Professional)) uni.insert(std::string(d));
    for (const auto& p : panelCatalog()) CHECK(uni.count(std::string(p.dock)) == 1 || panelsTabOnlyDock(p.dock) || reviewHubDock(p.dock));
    for (const auto& u : uni) CHECK(findPanel(u) != nullptr);
    // duplicate pairs
    int hidden = 0, kept = 0;
    for (const auto& d : duplicatePairs()) {
        CHECK(!d.evidence.empty());
        if (d.hidden) {
            ++hidden;
            CHECK(d.evidence.find("test_dock_consolidation") != std::string_view::npos);
        } else {
            ++kept;
            CHECK(d.evidence.find("different") != std::string_view::npos);
        }
    }
    CHECK(hidden == 4 && kept == 3);
    std::printf("shell_consolidation_check: OK\n");
    return 0;
}
