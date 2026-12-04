#pragma once
// Round 4 Studio tab task pages and top-level tabs (MG-596, MG-597). Qt-free (mg_core).
//
// docs/lab/engineering/rounds/round4/ux/information-architecture.md section 2 with the owner decisions of 2026-12-02:
// - The Studio tab has four task pages: Create (Ctrl+1), Edit (Ctrl+2), Arrange (Ctrl+3) and Review (Ctrl+4). One
//   Review page absorbs the earlier Analyze and History workspaces; Ctrl+5 opens Review > History.
// - The five MG-393 workspaces stay the persisted view state (ids "compose", "edit", "arrange", "analyze", "history",
//   action object names actionWorkspace<Name>): a page is a view of one or two workspaces. Review shows the Analyze
//   workspace for every section except History, which is the History workspace.
// - Two top-level tabs, Studio | Panels, switched with Ctrl+Tab (tab-style) or one click; F6 region jumps stay.
// - Every catalogued panel (ia-catalogue.json item with a Panels group) has one anchor in the Panels tab; opening it
//   there moves its content there (one place, state kept); opening it from its page moves it back.
// Switching pages or tabs is view state only: it never changes the song, revision, selection, locks or transport.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/shell/presentation.h"

namespace mg::shell {

enum class StudioPage : std::uint8_t { Create, Edit, Arrange, Review };
inline constexpr std::array<StudioPage, 4> kStudioPages{StudioPage::Create, StudioPage::Edit, StudioPage::Arrange, StudioPage::Review};

std::string_view pageId(StudioPage p);     // "create", "edit", "arrange", "review" (ia-catalogue.json studio_pages ids)
std::string_view pageLabel(StudioPage p);  // "Create", "Edit", "Arrange", "Review"
std::optional<StudioPage> parsePage(std::string_view id);  // exact ids only
int pageDigit(StudioPage p);                               // 1..4 (Ctrl+1..Ctrl+4)
StudioPage pageForWorkspace(Workspace w);                  // Compose->Create, Analyze/History->Review
Workspace workspaceForPage(StudioPage p);                  // Create->Compose, Review->Analyze
// Review sections (MG-600 hub ids): the History section is the History workspace (Ctrl+5); every other section is the
// Analyze workspace, and Ctrl+4 from History opens the hub's default section, Approvals.
inline constexpr std::string_view kReviewOverviewSection = "approvals";
inline constexpr std::string_view kReviewHistorySection = "history";
std::string_view reviewSectionForWorkspace(Workspace w);  // "approvals", "history" or "" (not on Review)
// The workspace a Review section belongs to: "history" -> History, every other section -> Analyze.
Workspace workspaceForReviewSection(std::string_view section);

// ---- top-level tabs (MG-597) ----
enum class TopTab : std::uint8_t { Studio, Panels };
inline constexpr std::array<TopTab, 2> kTopTabs{TopTab::Studio, TopTab::Panels};
std::string_view topTabId(TopTab t);     // "studio", "panels"
std::string_view topTabLabel(TopTab t);  // "Studio", "Panels"
inline constexpr std::string_view kTopTabSwitchKey = "Ctrl+Tab";      // owner decision 2026-12-02 (tab-style switch)
inline constexpr std::string_view kTopTabActionId = "actionSwitchStudioPanels";

// ---- panel anchors ----
// Where a catalogued panel lives in the window: the dock (object name) and, for a dock tab, the tab id (the "mgTab"
// or "roleView" property of the tab page). Moving a panel moves its dock's content; a tab anchor selects its tab.
struct PanelRef {
    std::string dock;
    std::string tab;  // empty for a whole dock
};
// Catalogue item id -> PanelRef: "dock:<dock>", "tab:<dock>/<tab>", "panel:<Class>" (a built panel the shell hosts in
// a dock of its own, see builtPanelDocks()). Empty for any other kind or an unknown built panel.
std::optional<PanelRef> panelRefForItem(std::string_view itemId);
struct BuiltPanelDock {
    std::string_view panelClass;  // catalogue "panel:<Class>"
    std::string_view dock;        // the dock the Studio 2.0 shell hosts it in
    StudioPage page;              // the page whose layout shows it (ia-catalogue.json home)
};
const std::vector<BuiltPanelDock>& builtPanelDocks();
// Docks no page shows by default: their home is the Panels tab (or Settings, until MG-601). Reachable from the Panels
// tab and, as a mirror, View > Panels.
bool panelsTabOnlyDock(std::string_view dock);
// Docks whose content the MG-600 Review hub adopts (the dock keeps a "Moved to Review" placeholder): shown in Review
// (their hub section), never by a page layout.
bool reviewHubDock(std::string_view dock);

// ---- design-target navigation steps (no usability study; checked by script) ----
// Number of user actions from any Studio page to a panel: 0 when the panel is in the current page's default layout,
// otherwise 1 to switch page (when another page shows it) or 2 through the Panels tab (switch tab, pick panel).
int stepsToPanel(StudioPage from, Level level, std::string_view dock);

}  // namespace mg::shell
