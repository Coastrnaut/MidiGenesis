#pragma once
// Studio 2.0 responsive layout (MG-402). Qt-free policy for the shell's small-window behaviour:
// - the smallest guaranteed window (1280x720 logical pixels) and the centre editor's minimum working area;
// - the fold state of the three panel areas (left, right, bottom): folded by the musician or automatically, with the
//   docks that were visible and in front when the area was folded, so unfolding restores exactly that set;
// - the automatic fold/unfold planner (fold bottom, then right, then left until the centre fits; unfold only automatic
//   folds, in reverse order, when they fit again; folds made by the musician are never touched);
// - the critical controls that must stay visible and unclipped at 1280x720 in every workspace (contract table);
// - the fold commands (ids, labels, keys).
// View preferences only: never part of the song, the workspace database or an export.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/presentation.h"

namespace mg::shell {

inline constexpr int kMinViewportWidth = 1280;
inline constexpr int kMinViewportHeight = 720;
// Comfortable editing area of the centre (workspace page); below it panel areas fold automatically. Larger than the
// widgets' hard minimums, which only stop the window from shrinking further.
inline constexpr int kCentreMinWidth = 960;
inline constexpr int kCentreMinHeight = 420;

inline constexpr std::array<PanelArea, 3> kPanelAreas{PanelArea::Left, PanelArea::Right, PanelArea::Bottom};
std::string_view panelAreaId(PanelArea a);  // "left", "right", "bottom"

enum class FoldMode : std::uint8_t { None, User, Automatic };

struct AreaFold {
    FoldMode mode = FoldMode::None;
    std::vector<std::string> panels;  // dock object names visible when the area was folded (catalog order)
    std::vector<std::string> front;   // the docks of `panels` that were in front of their tab group
    bool operator==(const AreaFold&) const = default;
};

struct FoldState {
    std::array<AreaFold, 3> areas{};  // indexed by PanelArea
    AreaFold& at(PanelArea a) { return areas[static_cast<std::size_t>(a)]; }
    const AreaFold& at(PanelArea a) const { return areas[static_cast<std::size_t>(a)]; }
    bool folded(PanelArea a) const { return at(a).mode != FoldMode::None; }
    bool anyFolded() const;
    bool operator==(const FoldState&) const = default;
};

// Text form "v1;left=u:dockA,dockB/dockA;right=;bottom=a:dockQuality/dockQuality" (mode u|a, visible list, '/',
// front list). Panel names must be catalog docks.
std::string encodeFoldState(const FoldState& s);
// nullopt for anything malformed, of another version or naming a dock outside the catalog (the caller keeps no folds).
std::optional<FoldState> decodeFoldState(std::string_view text);
// Settings key "shell/fold/<workspace>/<level>" (next to the MG-395 saved layout).
std::string foldSettingKey(Workspace w, Level l);
// Settings key "shell/editSplitter/<level>" of the Edit page splitter sizes.
std::string editSplitterSettingKey(Level l);

// ---- automatic fold planner ----
struct AreaExtent {
    bool visible = false;  // the area holds docked panels (shown, or folded with remembered panels)
    int extent = 0;        // width for left/right, height for bottom (logical pixels)
    bool pinned = false;   // the musician brought this area back after an automatic fold: never folded automatically
                           // again until the window has room for every area
};
struct FitInput {
    int windowWidth = 0, windowHeight = 0;  // logical window size
    int chromeHeight = 0;                    // menu bar + header + status bar
    std::array<AreaExtent, 3> areas{};       // indexed by PanelArea; current extents (or last known for folded areas)
};
// Whether the centre keeps its minimum working area with the given areas shown.
bool centreFits(const FitInput& in, const std::array<bool, 3>& shown);
// Areas to fold now (in order) so the centre fits: the bottom area while the height is short, then the right and the
// left area while the width is short; only areas that are shown, not folded and not pinned. Empty when it fits; an
// area that cannot help the short dimension is never folded.
std::vector<PanelArea> autoFoldPlan(const FitInput& in, const FoldState& s);
// Automatically folded areas to unfold now, in reverse fold order (left, right, bottom), each only if the centre still
// fits with it shown (using its last known extent). Musician folds are never in the result.
std::vector<PanelArea> autoUnfoldPlan(const FitInput& in, const FoldState& s);

// ---- fold commands ----
struct FoldCommand {
    std::string_view id;     // dispatcher / QAction object name
    std::string_view label;  // menu text without access key
    std::string_view keys;   // portable key text
    std::optional<PanelArea> area;  // nullopt = Focus on editor (all three)
};
const std::vector<FoldCommand>& foldCommands();

// ---- critical controls ----
// Object names of the controls that must be visible, inside the window and unclipped at 1280x720 for workspace `w`
// (header controls first, then the page's own primary controls).
std::vector<std::string_view> criticalControls(Workspace w);
// MG-1076: controls that are critical only once a state is reached (checked after the state, same rules).
// States: song_created, idea_imported, proposal_pending. Empty for every workspace but Compose.
struct StateCriticalControl {
    std::string_view control;
    std::string_view state;
};
std::vector<StateCriticalControl> stateCriticalControls(Workspace w);
const std::vector<std::string_view>& headerCriticalControls();

}  // namespace mg::shell
