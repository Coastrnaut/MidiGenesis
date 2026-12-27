#pragma once
// MG-1640 (CAP-0229 AC-5): revert one older version of a workspace song and keep every later edit that does not overlap
// it. Contract: specs/1640-mg-1640-song-workspace-musician-persist-part-2-of-2-part-5/contracts/version-revert.md.
//
// The version and its single parent are read from the workspace; the change between them is merged back out of the
// branch head with the MG-1576 three-way merge (roll::scopedUndo, whole tracks, every track in both), so both song kinds
// share one overlap rule; the result is stored as exactly one manual edit by the person ("Revert version N") through the
// DocumentBridge, whose commit checks the base token, locks and region locks. Stored versions are never edited.
// Kept in the pianoroll module (which already reads the workspace) so that workspace gains no edge to pianoroll; the
// names stay in mg::ws as the contract gives them. Qt-free, no network, no provider call.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::ws {

inline constexpr const char* kRevertVersionError = "ws.revert.version";             // first, merge, unknown or off-line version
inline constexpr const char* kRevertUnsupportedPartError = "ws.revert.unsupported_part";  // a part other than track notes/settings, or a lock
inline constexpr const char* kRevertConflictError = "ws.revert.conflict";            // a later version touched the same material
inline constexpr const char* kRevertNothingError = "ws.revert.nothing";              // the version changed nothing in tracks

struct RevertResult {
    CommitResult commit;
    int restored = 0, removed = 0, settingsRestored = 0;
    std::string label;  // "Revert version <sequence>"
};

// Reverts `version` (a "rev_" id on the bridge branch's first-parent line) against the head the person read
// (`baseToken`). Errors: ws.service.not_permitted (caller not the person), ws.service.stale (baseToken is not the
// bridge's head), ws.revert.version, ws.revert.unsupported_part ("the version changed the <part>; only track notes and
// track settings can be reverted"), ws.revert.conflict (up to 20 overlaps listed), ws.revert.nothing, ws.service.locked,
// and the commit's own refusals (ws.service.stale, ws.service.locked, ws.service.read_only, ws.store.*). A refusal stores
// nothing.
Result<RevertResult> revertVersion(DocumentBridge& bridge, std::string_view baseToken, std::string_view version, const Actor& caller);

}  // namespace mg::ws
