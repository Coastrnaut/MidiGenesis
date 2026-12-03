// Qt-free Studio pages and IA catalogue check (MG-596, MG-597): links only mg_core; runs in every preset.
// - four pages (ids, labels, Ctrl+1..4 digits), workspace <-> page mapping, Review sections (Ctrl+5 = History);
// - top-level tabs Studio | Panels and the Ctrl+Tab switch key (owner decision 2026-12-02);
// - catalogue item ids -> dock and tab (dock:, tab:, panel:), the four built panels hosted in docks of their own;
// - the embedded ia-catalogue.json parses; every catalogued panel resolves to a dock the shell manages (layout table)
//   or a dock tab of a managed dock; every managed dock is on a page or anchored only in the Panels tab;
// - parseIaCatalogue refuses broken input (not JSON, no items) and validateIaCatalogue duplicate ids, unknown groups and
//   missing help;
// - design-target steps: a page panel is 0 or 1 step away, a Panels-tab-only panel 2 steps.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/shell/review_hub.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

static_assert(kStudioPages.size() == 4);
static_assert(kTopTabs.size() == 2);
static_assert(kLayoutVersion == 596);

namespace {
bool onSomePage(std::string_view dock) {
    for (Workspace w : kWorkspaces)
        for (Level l : {Level::Simple, Level::Professional})
            for (auto d : defaultPanels(w, l))
                if (d == dock) return true;
    return false;
}
const char* kMinimal = R"({"schema_version":1,"studio_pages":[{"id":"create","name":"Create","key":"Ctrl+1","purpose":"p"}],
"panels_groups":[{"id":"edit","name":"Edit","purpose":"p"}],"settings_sections":[],
"items":[{"id":"dock:dockTracks","kind":"dock","name":"Tracks","purpose":"p","help":"Tracks help.","keys":"k",
"home":{"type":"contextual","target":"edit/left"},"panels_group":"edit","current":"c","moved_by":"MG-596","primary":true,"reachable_today":true}]})";
}  // namespace

MG_TEST_MAIN(shell_pages_check) {
    // ---- pages ----
    const char* ids[] = {"create", "edit", "arrange", "review"};
    const char* labels[] = {"Create", "Edit", "Arrange", "Review"};
    for (std::size_t i = 0; i < kStudioPages.size(); ++i) {
        const StudioPage p = kStudioPages[i];
        CHECK(pageId(p) == ids[i]);
        CHECK(pageLabel(p) == labels[i]);
        CHECK(pageDigit(p) == int(i) + 1);
        CHECK(parsePage(ids[i]) == p);
        CHECK(pageForWorkspace(workspaceForPage(p)) == p);
    }
    CHECK(!parsePage("analyze") && !parsePage("") && !parsePage("Create"));
    CHECK(pageForWorkspace(Workspace::Compose) == StudioPage::Create);
    CHECK(pageForWorkspace(Workspace::Analyze) == StudioPage::Review);
    CHECK(pageForWorkspace(Workspace::History) == StudioPage::Review);
    CHECK(workspaceForPage(StudioPage::Review) == Workspace::Analyze);  // Ctrl+4: the overview
    CHECK(reviewSectionForWorkspace(Workspace::Analyze) == kReviewOverviewSection);
    CHECK(reviewSectionForWorkspace(Workspace::History) == kReviewHistorySection);
    CHECK(reviewSectionForWorkspace(Workspace::Edit).empty());
    CHECK(workspaceForReviewSection("history") == Workspace::History);
    CHECK(workspaceForReviewSection("analyze") == Workspace::Analyze);
    CHECK(workspaceForReviewSection("proposals") == Workspace::Analyze);  // MG-600 sections belong to the overview
    // ---- top-level tabs ----
    CHECK(topTabId(TopTab::Studio) == "studio" && topTabId(TopTab::Panels) == "panels");
    CHECK(topTabLabel(TopTab::Studio) == "Studio" && topTabLabel(TopTab::Panels) == "Panels");
    CHECK(kTopTabSwitchKey == "Ctrl+Tab");
    // ---- refs ----
    auto r = panelRefForItem("dock:dockMgl");
    CHECK(r && r->dock == "dockMgl" && r->tab.empty());
    r = panelRefForItem("tab:dockRoles/findings");
    CHECK(r && r->dock == "dockRoles" && r->tab == "findings");
    r = panelRefForItem("panel:RegionLockPanel");
    CHECK(r && r->dock == "dockRegionLocks" && r->tab.empty());
    CHECK(!panelRefForItem("action:actionSave") && !panelRefForItem("panel:Nope") && !panelRefForItem("tab:dockX") &&
          !panelRefForItem("dock:") && !panelRefForItem(""));
    CHECK(builtPanelDocks().size() == 3);  // the timeline comparison lives in the MG-600 Review hub
    std::set<std::string> built;
    for (const auto& b : builtPanelDocks()) {
        CHECK(findPanel(b.dock));  // managed by the page layouts
        CHECK(built.insert(std::string(b.dock)).second);
        bool shown = false;
        for (Level l : {Level::Simple, Level::Professional})
            for (auto d : defaultPanels(workspaceForPage(b.page), l)) shown = shown || d == b.dock;
        CHECK(shown);  // on its catalogue page
    }
    // ---- every managed dock has a home ----
    for (const auto& p : panelCatalog()) {
        CHECK(onSomePage(p.dock) || panelsTabOnlyDock(p.dock) || reviewHubDock(p.dock));
        CHECK(!(onSomePage(p.dock) && (panelsTabOnlyDock(p.dock) || reviewHubDock(p.dock))));
    }
    CHECK(panelsTabOnlyDock("dockMgl") && panelsTabOnlyDock("dockGenerators") && panelsTabOnlyDock("dockRoles"));
    CHECK(!panelsTabOnlyDock("dockTracks") && !panelsTabOnlyDock("dockNope"));
    // ---- steps (design targets) ----
    CHECK(stepsToPanel(StudioPage::Edit, Level::Simple, "dockTracks") == 0);
    CHECK(stepsToPanel(StudioPage::Edit, Level::Simple, "instrumentPreviewDock") == 1);
    CHECK(kReviewOverviewSection == review::defaultSection() && kReviewHistorySection == review::historySection());  // MG-600 ids
    CHECK(stepsToPanel(StudioPage::Create, Level::Professional, "dockMgl") == 2);
    CHECK(stepsToPanel(StudioPage::Edit, Level::Professional, "dockRegionLocks") == 0);
    CHECK(stepsToPanel(StudioPage::Edit, Level::Simple, "dockNope") < 0);
    // ---- embedded catalogue ----
    const IaCatalogue& cat = iaCatalogue();
    CHECK(iaCatalogueError().empty());
    CHECK(!embeddedIaCatalogueText().empty());
    CHECK(cat.pages.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) CHECK(cat.pages[i].id == ids[i] && cat.pages[i].key == "Ctrl+" + std::to_string(i + 1));
    CHECK(cat.panelsGroups.size() == 8);
    CHECK(cat.items.size() >= 215);
    const auto panels = cat.panels("studio2");
    CHECK(panels.size() >= 67);
    std::size_t perGroup = 0;
    for (const auto& g : cat.panelsGroups) perGroup += cat.panelsIn(g.id).size();
    CHECK(perGroup == panels.size());
    std::size_t tabs = 0;
    for (const IaItem* it : panels) {
        CHECK(!it->help.empty() && it->help.size() <= 200);
        CHECK(cat.group(it->panelsGroup));
        auto ref = panelRefForItem(it->id);
        if (!ref && review::routeFor(it->id)) continue;  // a panel the MG-600 Review hub creates (timeline comparison)
        if (!ref) {
            std::fprintf(stderr, "no anchor for %s\n", it->id.c_str());
            return 1;
        }
        // A dock the page layouts do not manage is allowed only for header and start-screen homes (e.g. the MG-595 AI
        // activity dock opened from the status bar); it is still anchored in the Panels tab.
        const bool headerHome = it->homeType == "contextual" && (it->homeTarget.rfind("header/", 0) == 0 || it->homeTarget.rfind("start/", 0) == 0);
        if (!findPanel(ref->dock) && !headerHome) {
            std::fprintf(stderr, "panel %s lives in unmanaged dock %s\n", it->id.c_str(), ref->dock.c_str());
            return 1;
        }
        tabs += ref->tab.empty() ? 0 : 1;
    }
    CHECK(tabs >= 36);
    CHECK(cat.find("dock:dockMgl") && cat.find("dock:dockMgl")->panelsGroup == "create_ai");
    CHECK(!cat.find("dock:nope"));
    // primary items are never homed only in the Panels tab, the palette or a retire (governance rule, re-checked here)
    for (const auto& it : cat.items)
        if (it.primary) CHECK(it.homeType != "panels" && it.homeType != "palette" && it.homeType != "retire" && it.homeTarget.rfind("View >", 0) != 0);
    // ---- parser negatives ----
    CHECK(parseIaCatalogue(kMinimal).ok());
    CHECK(!parseIaCatalogue("not json").ok());
    CHECK(!parseIaCatalogue("{}").ok());
    std::string dup = kMinimal;
    dup.replace(dup.rfind("]}"), 2, R"(,{"id":"dock:dockTracks","kind":"dock","name":"T","purpose":"p","help":"h","home":{"type":"panels","target":"edit"},"panels_group":"edit"}]})");
    auto vd = parseIaCatalogue(dup);
    CHECK(vd.ok());
    auto d = validateIaCatalogue(vd.value());
    CHECK(!d.ok() && d.error().code == "shell.ia.duplicate");
    std::string badGroup = kMinimal;
    badGroup.replace(badGroup.find(R"("panels_group":"edit")"), 21, R"("panels_group":"zzz")");
    auto vg = parseIaCatalogue(badGroup);
    CHECK(vg.ok());
    auto g = validateIaCatalogue(vg.value());
    CHECK(!g.ok() && g.error().code == "shell.ia.group");
    std::string noHelp = kMinimal;
    noHelp.replace(noHelp.find(R"("help":"Tracks help.")"), 21, R"("help":"")");
    auto vh = parseIaCatalogue(noHelp);
    CHECK(vh.ok());
    auto h = validateIaCatalogue(vh.value());
    CHECK(!h.ok() && h.error().code == "shell.ia.help");
    CHECK(validateIaCatalogue(parseIaCatalogue(kMinimal).value()).ok());
    std::printf("shell_pages_check: OK (%zu catalogue items, %zu panels, %zu dock tabs)\n", cat.items.size(), panels.size(), tabs);
    return 0;
}
