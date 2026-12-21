// Round 4 Studio task pages and top-level tabs (MG-596, MG-597). See include/midigenesis/shell/pages.h.
#include "midigenesis/shell/pages.h"

#include <algorithm>

#include "midigenesis/shell/layout.h"

namespace mg::shell {

std::string_view pageId(StudioPage p) {
    switch (p) {
        case StudioPage::Create: return "create";
        case StudioPage::Edit: return "edit";
        case StudioPage::Arrange: return "arrange";
        case StudioPage::Review: return "review";
    }
    return "create";
}

std::string_view pageLabel(StudioPage p) {
    switch (p) {
        case StudioPage::Create: return "Create";
        case StudioPage::Edit: return "Edit";
        case StudioPage::Arrange: return "Arrange";
        case StudioPage::Review: return "Review";
    }
    return "Create";
}

std::optional<StudioPage> parsePage(std::string_view id) {
    for (StudioPage p : kStudioPages)
        if (pageId(p) == id) return p;
    return std::nullopt;
}

int pageDigit(StudioPage p) { return static_cast<int>(p) + 1; }

StudioPage pageForWorkspace(Workspace w) {
    switch (w) {
        case Workspace::Compose: return StudioPage::Create;
        case Workspace::Edit: return StudioPage::Edit;
        case Workspace::Arrange: return StudioPage::Arrange;
        case Workspace::Analyze:
        case Workspace::History: return StudioPage::Review;
    }
    return StudioPage::Create;
}

Workspace workspaceForPage(StudioPage p) {
    switch (p) {
        case StudioPage::Create: return Workspace::Compose;
        case StudioPage::Edit: return Workspace::Edit;
        case StudioPage::Arrange: return Workspace::Arrange;
        case StudioPage::Review: return Workspace::Analyze;
    }
    return Workspace::Compose;
}

std::string_view reviewSectionForWorkspace(Workspace w) {
    if (w == Workspace::Analyze) return kReviewOverviewSection;
    if (w == Workspace::History) return kReviewHistorySection;
    return {};
}

Workspace workspaceForReviewSection(std::string_view section) {
    return section == kReviewHistorySection ? Workspace::History : Workspace::Analyze;
}

std::string_view topTabId(TopTab t) { return t == TopTab::Panels ? "panels" : "studio"; }
std::string_view topTabLabel(TopTab t) { return t == TopTab::Panels ? "Panels" : "Studio"; }

const std::vector<BuiltPanelDock>& builtPanelDocks() {
    static const std::vector<BuiltPanelDock> k{
        {"RegionLockPanel", "dockRegionLocks", StudioPage::Edit},                 // MG-443, catalogue home edit/right
        {"ArrangementTemplatePanel", "dockArrangementTemplates", StudioPage::Arrange},  // MG-442, arrange/templates
        {"AgentOverlayPanel", "dockAgentOverlay", StudioPage::Arrange},          // MG-444, arrange/timeline overlay
    };
    return k;
}

std::optional<PanelRef> panelRefForItem(std::string_view itemId) {
    const auto colon = itemId.find(':');
    if (colon == std::string_view::npos) return std::nullopt;
    const std::string_view kind = itemId.substr(0, colon);
    const std::string_view rest = itemId.substr(colon + 1);
    if (rest.empty()) return std::nullopt;
    if (kind == "dock") return PanelRef{std::string(rest), {}};
    if (kind == "tab") {
        const auto slash = rest.find('/');
        if (slash == std::string_view::npos || slash == 0 || slash + 1 == rest.size()) return std::nullopt;
        return PanelRef{std::string(rest.substr(0, slash)), std::string(rest.substr(slash + 1))};
    }
    if (kind == "panel") {
        for (const auto& b : builtPanelDocks())
            if (b.panelClass == rest) return PanelRef{std::string(b.dock), {}};
    }
    return std::nullopt;
}

bool panelsTabOnlyDock(std::string_view dock) {
    static const std::string_view k[] = {"dockMgl", "dockGenerators", "dockRoles", "dockProviders", "dockFindingAudition"};
    return std::find(std::begin(k), std::end(k), dock) != std::end(k);
}

namespace {
bool listed(Workspace w, Level l, std::string_view dock) {
    const auto d = defaultPanels(w, l);
    return std::find(d.begin(), d.end(), dock) != d.end();
}
}  // namespace

bool reviewHubDock(std::string_view dock) {
    static const std::string_view k[] = {"dockCompare", "dockVariations", "dockQuality", "dockEvaluation", "dockRoles"};
    return std::find(std::begin(k), std::end(k), dock) != std::end(k);
}

int stepsToPanel(StudioPage from, Level level, std::string_view dock) {
    if (!findPanel(dock)) return -1;
    const Workspace here = workspaceForPage(from);
    if (listed(here, level, dock) || (from == StudioPage::Review && listed(Workspace::History, level, dock))) return 0;
    for (Workspace w : kWorkspaces)
        if (listed(w, level, dock)) return 1;  // one page switch
    return 2;                                  // Panels tab: switch tab, pick the panel
}

}  // namespace mg::shell
