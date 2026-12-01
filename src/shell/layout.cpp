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
        {"dockInspector", "Inspector", PanelArea::Right, true},  // MG-398
        {"dockProviders", "AI providers", PanelArea::Right, true},  // MG-399 Models + Provider studio
        {"dockComposer", "AI composer", PanelArea::Right, true},    // MG-399 Composer session + workbench
        {"dockNotifications", "Notifications", PanelArea::Bottom, true},  // MG-400
        {"dockRoles", "Roles", PanelArea::Right, true},                  // MG-481 role views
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
    const bool pro = l == Level::Professional;
    switch (w) {
        case Workspace::Compose:
            if (!pro) return {};
            return {"dockComposer", "dockMgl", "dockGenerators", "dockProviders", "dockVariations", "dockJobs", "dockNotifications", "dockRoles"};
        case Workspace::Edit:
            if (!pro) return {"dockTracks"};
            return {"dockTracks", "dockTrackManager", "dockChords", "dockSectionEdit", "dockInspector"};
        case Workspace::Arrange:
            if (!pro) return {"dockTracks", "instrumentPreviewDock"};
            return {"dockTracks", "dockTrackManager", "dockSectionEdit", "dockInspector", "dockHarmonyLane", "dockMotifLane",
                    "dockEnergyCurve", "instrumentPreviewDock", "instrumentBrowserDock", "trackMixerDock"};
        case Workspace::Analyze:
            if (!pro) return {"dockQuality"};
            return {"dockQuality", "dockEvaluation"};
        case Workspace::History:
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
