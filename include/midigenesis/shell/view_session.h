#pragma once
// Studio 2.0 session view restore (MG-404). Qt-free, part of mg_core.
// The view of a song as the musician left it - selected workspace and level, piano-roll zoom and scroll, the context
// inspector and the visible / active tracks - saved per project and branch, restored on reopen. A view session is a
// view preference: it never enters a revision, the score, the plan, the history or an export, and restoring it never
// changes the music revision. Stored as compact JSON (<= 4096 bytes, the view_preferences column limit) in the song
// workspace (scope "branch:<branch id>", key "shell.view"), or for a legacy .mgproj file in the per-user settings.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/shell/presentation.h"

namespace mg::shell {

inline constexpr int kViewSessionVersion = 1;
inline constexpr std::size_t kViewSessionMaxBytes = 4096;
inline constexpr std::size_t kViewSessionMaxTracks = 256;
inline constexpr std::string_view kViewSessionKey = "shell.view";

struct ViewSession {
    Workspace workspace = Workspace::Compose;
    Level level = Level::Simple;
    // Piano-roll viewport (MG-408 units): time zoom num/den pixels per tick, row height, scroll.
    std::int64_t zoomNum = 1, zoomDen = 4;
    int rowHeight = 8;
    std::int64_t scrollX = 0, scrollY = 0;
    bool inspectorVisible = false;
    std::vector<StableId> hiddenTracks;  // sorted, unique
    StableId activeTrack = 0;             // 0 = none
    bool operator==(const ViewSession&) const = default;
};

// Canonical JSON text {"v":1,"workspace":"edit",...}. Errors: shell.view.too_large (more than kViewSessionMaxBytes or
// kViewSessionMaxTracks hidden tracks).
Result<std::string> encodeViewSession(const ViewSession& v);
// Errors: shell.view.malformed (not JSON / not an object / wrong types), shell.view.version (another version),
// shell.view.out_of_range (zoom, row height or scroll outside the MG-408 bounds; ids 0). Unknown keys are ignored.
Result<ViewSession> decodeViewSession(std::string_view text);
// Scope of a branch in the workspace view_preferences table ("branch:<id>", 1..64 bytes).
std::string viewScopeForBranch(std::string_view branchId);
// The view adapted to the current song: hidden and active tracks that no longer exist are dropped (restore never
// invents tracks); returns the number of dropped references.
std::size_t reconcileViewSession(ViewSession& v, const std::vector<StableId>& trackIds);
// MG-1620: the message for a view that was not saved (shell.view.too_large at encoding, ws.service.view_value at the
// store): "The view of this song was not saved (<code>); the song itself is not affected." One text for both paths.
std::string viewNotSavedMessage(std::string_view code);

}  // namespace mg::shell
