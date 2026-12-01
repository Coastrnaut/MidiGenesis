#pragma once
// Studio 2.0 dock consolidation (MG-399). Qt-free table (mg_core).
// Contract: specs/399-mg-399-dock-consolidation/contracts/consolidation-contract.md.
//
// In the Studio 2.0 shell the Models and Provider studio docks are merged into one "AI providers" dock and the
// Composer session and Composer workbench docks into one "AI composer" dock (tabs hold the existing widgets). The old
// docks stay as objects (classic is unchanged) and every request to show one is redirected to its merged dock and tab.
// A Models control is hidden in the merged view only when a parity test shows its Provider studio twin changes the
// same state; look-alike pairs with different meaning stay visible.
#include <optional>
#include <string_view>
#include <vector>

namespace mg::shell {

struct MergedTab {
    std::string_view id;     // "setup", "providerStudio", "session", "workbench"
    std::string_view label;  // "Setup", "Provider studio", "Session", "Workbench"
};

struct MergedPanel {
    std::string_view dock;   // "dockProviders", "dockComposer"
    std::string_view label;  // "AI providers", "AI composer"
    std::vector<MergedTab> tabs;
};

struct ConsolidatedDock {
    std::string_view oldDock;      // e.g. "dockModels"
    std::string_view mergedDock;   // e.g. "dockProviders"
    std::string_view tab;          // e.g. "setup"
    std::string_view showCommand;  // e.g. "actionShowModels"
};

struct DuplicatePair {
    std::string_view twin;  // Models control (object name)
    std::string_view kept;  // Provider studio control (object name)
    bool hidden = false;    // hidden in the merged Setup tab
    std::string_view evidence;  // parity test (hidden) or the reason it is kept
};

const std::vector<MergedPanel>& mergedPanels();
const std::vector<ConsolidatedDock>& consolidatedDocks();
const std::vector<DuplicatePair>& duplicatePairs();
// The merged dock and tab for an old dock; empty for any other dock.
std::optional<ConsolidatedDock> redirectFor(std::string_view oldDock);
bool isConsolidatedDock(std::string_view dock);

}  // namespace mg::shell
