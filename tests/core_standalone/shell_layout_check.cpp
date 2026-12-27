// Qt-free workspace layout check (MG-395): links only mg_core; runs in every preset.
// Acceptance: all advanced existing functions available; no new project on mode switch.
// - catalog: 12 classic docks (object names as in the classic studio; MG-399 merged Models, Provider studio, Composer
//   session and Composer workbench into the shell's AI providers and AI composer docks) plus the shell's 9 docks
//   (5 arrangement docks, MG-398 Inspector, MG-399 AI providers and AI composer, MG-400 Notifications), unique;
// - every default layout names only catalog docks, without duplicates;
// - Simple layout of each workspace is a subset of its Professional layout;
// - every panel has a home: a page's Professional layout, or (MG-596) the Panels tab only (MGL plan, Generators, Roles,
//   AI providers: catalogue homes in the Panels tab or Settings);
// - Professional exposes track manager, arrangement (timeline page + arrangement docks), piano roll (Edit page),
//   inspector and analysis panels;
// - layout keys are distinct per workspace x level and are view preferences (shell/ prefix).
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

static_assert(kLayoutVersion == 596);  // MG-596 Studio task pages (was 399, MG-399 consolidated docks)

MG_TEST_MAIN(shell_layout_check) {
    const char* classic[] = {"dockTracks", "dockChords", "dockQuality", "dockVariations", "dockJobs",
                             "dockEvaluation", "dockLibrary", "dockMgl", "dockGenerators",
                             "instrumentPreviewDock", "instrumentBrowserDock", "trackMixerDock"};
    const char* merged[] = {"dockModels", "dockProviderStudio", "dockComposerSession", "dockComposerWorkbench"};
    std::set<std::string> all;
    for (const auto& p : panelCatalog()) {
        CHECK(all.insert(std::string(p.dock)).second);
        CHECK(!p.label.empty());
        CHECK(findPanel(p.dock) == &p);
    }
    CHECK(all.size() == 30);  // MG-481 added dockRoles; MG-596 the Compare dock and three built panel docks; MG-1414 dockAlbum; MG-3794 dockFindingAudition; MG-3030 dockBoundaryCadences and dockPunchJoins (was 28)
    for (const char* m : merged) CHECK(!findPanel(m));  // MG-399: shown only through dockProviders / dockComposer
    for (const char* s : {"dockInspector", "dockProviders", "dockComposer", "dockNotifications", "dockRoles", "dockCompare", "dockRegionLocks",
                          "dockArrangementTemplates", "dockAgentOverlay"})
        CHECK(findPanel(s) && findPanel(s)->shellOnly);
    int classicCount = 0;
    for (const char* c : classic) {
        const PanelInfo* p = findPanel(c);
        CHECK(p && !p->shellOnly);
        ++classicCount;
    }
    CHECK(classicCount == 12);
    CHECK(!findPanel("dockNope"));
    std::set<std::string> proUnion, pages, keys;
    for (Workspace w : kWorkspaces) {
        CHECK(pages.insert(std::string(centralPage(w))).second);
        std::set<std::string> simple, pro;
        for (auto d : defaultPanels(w, Level::Simple)) {
            CHECK(findPanel(d));
            CHECK(simple.insert(std::string(d)).second);
        }
        for (auto d : defaultPanels(w, Level::Professional)) {
            CHECK(findPanel(d));
            CHECK(pro.insert(std::string(d)).second);
            proUnion.insert(std::string(d));
        }
        for (const auto& d : simple) CHECK(pro.count(d) == 1);  // Simple is a subset of Professional
        CHECK(pro.size() > simple.size());                       // Professional adds panels in every workspace
        for (Level l : {Level::Simple, Level::Professional}) {
            const std::string k = layoutSettingKey(w, l);
            CHECK(k.rfind("shell/layout/", 0) == 0);
            CHECK(keys.insert(k).second);
        }
    }
    // every panel has a home: a page (MG-596), the Panels tab only, or the Review hub (MG-600 adopts its content)
    for (const auto& d : all) CHECK(proUnion.count(d) == 1 || panelsTabOnlyDock(d) || reviewHubDock(d));
    for (const auto& d : proUnion) CHECK(!reviewHubDock(d));
    for (const auto& d : proUnion) CHECK(!panelsTabOnlyDock(d));
    // the professional layout exposes the named function groups
    auto has = [](Workspace w, const char* d) {
        for (auto x : defaultPanels(w, Level::Professional))
            if (x == d) return true;
        return false;
    };
    CHECK(has(Workspace::Edit, "dockTrackManager") && has(Workspace::Arrange, "dockTrackManager"));    // track manager
    CHECK(has(Workspace::Arrange, "dockSectionEdit") && has(Workspace::Arrange, "dockHarmonyLane"));   // arrangement
    CHECK(has(Workspace::Edit, "dockChords") && has(Workspace::Edit, "dockSectionEdit"));             // inspector
    CHECK(has(Workspace::Edit, "dockInspector") && has(Workspace::Arrange, "dockInspector"));         // MG-398
    CHECK(has(Workspace::Compose, "dockComposer") && panelsTabOnlyDock("dockProviders"));            // MG-399, MG-596
    CHECK(has(Workspace::History, "dockNotifications"));                                             // MG-400
    CHECK(reviewHubDock("dockQuality") && reviewHubDock("dockEvaluation"));                           // analysis: Review hub
    CHECK(centralPage(Workspace::Edit) == "editPage" && centralPage(Workspace::Arrange) == "arrangePage");  // roll, timeline
    CHECK(showsProfessionalParts(Level::Professional) && !showsProfessionalParts(Level::Simple));
    // MG-596: Create shows the AI composer at the professional level; the region locks on Edit, the
    // arrangement templates and AI work overlay on Arrange, timeline comparison on Review > History.
    CHECK(defaultPanels(Workspace::Compose, Level::Simple).empty());  // the Create page alone; its AI card opens the composer
    CHECK(has(Workspace::Edit, "dockRegionLocks") && has(Workspace::Arrange, "dockArrangementTemplates"));
    CHECK(has(Workspace::Arrange, "dockAgentOverlay") && !findPanel("dockTimelineCompare"));  // the hub owns the timeline panel
    CHECK(reviewHubDock("dockCompare") && reviewHubDock("dockVariations") && !has(Workspace::Analyze, "dockCompare"));
    std::printf("shell_layout_check: OK (%zu panels, %zu professional)\n", all.size(), proUnion.size());
    return 0;
}
