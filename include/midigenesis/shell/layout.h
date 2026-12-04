#pragma once
// Studio 2.0 workspace layouts (MG-395). Qt-free table of which panels each workspace shows at each presentation
// level, following docs/lab/engineering/rounds/round3/ux/information-architecture.md section 3. Panels are the studio's existing docks,
// identified by their stable object names (layouts are keyed by object name, S383/S676); a layout only changes
// visibility, never the song. Professional layouts expose track manager, arrangement, piano roll, inspector and
// analysis; every panel stays reachable through View > Panels at both levels.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/shell/presentation.h"

namespace mg::shell {

enum class PanelArea : std::uint8_t { Left, Right, Bottom };

struct PanelInfo {
    std::string_view dock;   // QDockWidget object name
    std::string_view label;  // glossary label
    PanelArea area;
    bool shellOnly;          // created only by the Studio 2.0 shell (arrangement panels); others exist in both shells
};

// Every dock the Studio 2.0 shell manages, in creation order (the 16 classic docks, then the shell's own docks).
const std::vector<PanelInfo>& panelCatalog();
const PanelInfo* findPanel(std::string_view dock);

// Centre page of each workspace (object name of the page widget in the workspace stack).
std::string_view centralPage(Workspace w);  // "composePage", "editPage", "arrangePage", "analyzePage", "historyPage"

// Default visible docks for a workspace and level. Simple layouts are a subset of the Professional layout of the same
// workspace; the union of all Professional layouts is the whole catalog.
std::vector<std::string_view> defaultPanels(Workspace w, Level l);
// Whether the centre page shows its professional parts (arrangement above the roll, velocity/controller lanes).
bool showsProfessionalParts(Level l);

// Settings key of a saved (user-arranged) layout: "shell/layout/<workspace>/<level>". View preference, never song data.
std::string layoutSettingKey(Workspace w, Level l);
inline constexpr int kLayoutVersion = 596;  // MG-596 Studio task pages (was 399 MG-399, 392)  // QMainWindow::saveState version; a change discards saved layouts

}  // namespace mg::shell
