// Studio 2.0 dock consolidation (MG-399). See include/midigenesis/shell/consolidation.h.
#include "midigenesis/shell/consolidation.h"

namespace mg::shell {

const std::vector<MergedPanel>& mergedPanels() {
    static const std::vector<MergedPanel> k{
        {"dockProviders", "AI providers", {{"setup", "Setup"}, {"providerStudio", "Provider studio"}}},
        {"dockComposer", "AI composer", {{"session", "Session"}, {"workbench", "Workbench"}}},
    };
    return k;
}

const std::vector<ConsolidatedDock>& consolidatedDocks() {
    static const std::vector<ConsolidatedDock> k{
        {"dockModels", "dockProviders", "setup", "actionShowModels"},
        {"dockProviderStudio", "dockProviders", "providerStudio", "actionShowProviderStudio"},
        {"dockComposerSession", "dockComposer", "session", "actionShowComposerSession"},
        {"dockComposerWorkbench", "dockComposer", "workbench", "actionComposerWorkbench"},
    };
    return k;
}

const std::vector<DuplicatePair>& duplicatePairs() {
    static const std::vector<DuplicatePair> k{
        {"claudeAccounts", "studioAccounts", true, "test_dock_consolidation parityAccounts: same ModelManager account pool"},
        {"switchAccount", "studioSwitchAccount", true, "test_dock_consolidation parityAccounts: both call ModelManager::switchAccount"},
        {"keyFilePath", "studioKeyFilePath", true, "test_dock_consolidation parityKeyFile: same ProviderSettings key-file path"},
        {"loadKeyFile", "studioLoadKeyFile", true, "test_dock_consolidation parityKeyFile: both call ModelManager::loadKeyFile"},
        {"providerMaxRequests", "studioMaxRequests", false,
         "different settings: provider request limit per session (Compose with provider) vs session budget"},
        {"providerMaxTokens", "studioMaxTokens", false, "different settings: output tokens per request vs session token budget"},
        {"providerStatus", "studioStatus", false, "different content: configured provider gate status vs mode summary"},
    };
    return k;
}

std::optional<ConsolidatedDock> redirectFor(std::string_view oldDock) {
    for (const auto& c : consolidatedDocks())
        if (c.oldDock == oldDock) return c;
    return std::nullopt;
}

bool isConsolidatedDock(std::string_view dock) { return redirectFor(dock).has_value(); }

}  // namespace mg::shell
