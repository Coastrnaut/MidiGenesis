#include "midigenesis/shell/layout.h"

namespace mg::shell {

const std::vector<PanelInfo>& panelCatalog() {
    static const std::vector<PanelInfo> k{
        {"dockTracks", "Tracks", PanelArea::Left, false},
        {"dockChords", "Chords", PanelArea::Right, false},
        {"dockQuality", "Quality", PanelArea::Bottom, false},
        {"dockVariations", "Variations", PanelArea::Bottom, false},
        {"dockJobs", "Jobs", PanelArea::Bottom, false},
        {"dockEvaluation", "Evaluation", PanelArea::Bottom, false},
        {"dockLibrary", "Library", PanelArea::Right, false},
        {"dockMgl", "MGL plan", PanelArea::Right, false},
        {"dockGenerators", "Generators", PanelArea::Right, false},
        {"instrumentPreviewDock", "Instrument preview", PanelArea::Bottom, false},
        {"instrumentBrowserDock", "Instrument browser", PanelArea::Bottom, false},
        {"trackMixerDock", "Track mixer", PanelArea::Bottom, false},
        {"dockTrackManager", "Track manager", PanelArea::Left, true},
        {"dockSectionEdit", "Section inspector", PanelArea::Right, true},
        {"dockHarmonyLane", "Harmony lane", PanelArea::Bottom, true},
        {"dockMotifLane", "Motif lane", PanelArea::Bottom, true},
        {"dockEnergyCurve", "Energy curve", PanelArea::Bottom, true},
        {"dockAlbum", "Album", PanelArea::Bottom, true},  // MG-1414
        {"dockInspector", "Inspector", PanelArea::Right, true},  // MG-398
        {"dockFindingAudition", "Finding audition", PanelArea::Right, true},  // MG-3794
        {"dockProviders", "AI providers", PanelArea::Right, true},  // MG-399 Models + Provider studio
        {"dockComposer", "AI composer", PanelArea::Right, true},    // MG-399 Composer session + workbench
        {"dockNotifications", "Notifications", PanelArea::Bottom, true},  // MG-400
        {"dockRoles", "Roles", PanelArea::Right, true},                  // MG-481 role views
        {"dockCompare", "Compare candidates", PanelArea::Right, true},   // MG-511 follow-up; MG-596 on Review
        {"dockRegionLocks", "Region locks", PanelArea::Right, true},     // MG-443 panel, MG-596 hosted on Edit
        {"dockArrangementTemplates", "Arrangement templates", PanelArea::Right, true},  // MG-442, MG-596 on Arrange
        {"dockAgentOverlay", "AI work overlay", PanelArea::Bottom, true},               // MG-444, MG-596 on Arrange
        {"dockBoundaryCadences", "Boundary cadences", PanelArea::Bottom, true},         // MG-3030 on Arrange
        {"dockPunchJoins", "Punch joins", PanelArea::Right, true},                     // MG-3030 on Edit
    };
    return k;
}

const PanelInfo* findPanel(std::string_view dock) {
    for (const auto& p : panelCatalog())
        if (p.dock == dock) return &p;
    return nullptr;
}

std::string_view centralPage(Workspace w) {
    switch (w) {
        case Workspace::Compose: return "composePage";
        case Workspace::Edit: return "editPage";
        case Workspace::Arrange: return "arrangePage";
        case Workspace::Analyze: return "analyzePage";
        case Workspace::History: return "historyPage";
    }
    return "composePage";
}

std::vector<std::string_view> defaultPanels(Workspace w, Level l) {
    // MG-596 page table (resources/ux/ia-catalogue.json homes; specs/596-mg-596-main-window-layout-redesign/data-model.md).
    // Compose = Create, Analyze = Review (hub sections), History = Review > History. The MGL plan, Generators, Roles, AI
    // providers and Finding audition (on the Edit page it squeezed the track docks at 1280x720) are anchored only in the Panels tab (pages.h panelsTabOnlyDock); the docks whose content the Review hub
    // adopts are shown in Review, not by a layout (reviewHubDock); a panel may show on several pages.
    const bool pro = l == Level::Professional;
    switch (w) {
        case Workspace::Compose:
            if (!pro) return {};  // the Create page alone at Simple: its Compose with AI card opens the AI composer
            return {"dockComposer", "dockJobs", "dockNotifications"};
        case Workspace::Edit:
            if (!pro) return {"dockTracks"};
            return {"dockTracks", "dockTrackManager", "dockChords", "dockSectionEdit", "dockInspector", "dockRegionLocks", "dockPunchJoins"};
        case Workspace::Arrange:
            if (!pro) return {"dockTracks", "instrumentPreviewDock"};
            return {"dockTracks", "dockTrackManager", "dockSectionEdit", "dockInspector", "dockArrangementTemplates", "dockHarmonyLane",
                    "dockMotifLane", "dockEnergyCurve", "dockAlbum", "instrumentPreviewDock", "instrumentBrowserDock", "trackMixerDock", "dockAgentOverlay",
                    "dockBoundaryCadences"};  // MG-3030
        case Workspace::Analyze:  // the Review hub (MG-600) holds quality, evaluation, variations, compare and findings
            if (!pro) return {};
            return {"dockJobs", "dockNotifications"};
        case Workspace::History:  // the hub's History section holds versions and the timeline comparison
            if (!pro) return {"dockLibrary"};
            return {"dockLibrary", "dockJobs", "dockNotifications"};
    }
    return {};
}

bool showsProfessionalParts(Level l) { return l == Level::Professional; }

std::string layoutSettingKey(Workspace w, Level l) {
    return "shell/layout/" + std::string(workspaceId(w)) + "/" + std::string(levelId(l));
}

}  // namespace mg::shell
