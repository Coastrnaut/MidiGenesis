#pragma once
// Last viewed branch (MG-1643 AC-2). Contract:
// specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/contracts/recovery-and-history.md (research R2).
// The branch the person last viewed is a song-wide view preference (MG-404 view state, scope "song", key
// "last_branch", value the branch id), written when the person switches branches; it is never a version, head,
// checkpoint or decision. reopenBranch reads it and names the branch explicitly: "Opened on <name> (last viewed).";
// an archived branch gives main with "<name> is archived; main is open."; none recorded, or a branch that no longer
// exists or cannot be read, gives main with "No branch was recorded; main is open.". Reopening only reads: it never
// changes a branch head and never applies, accepts or rejects a pending candidate. Part of mg_core: no Qt, no network.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr std::string_view kLastBranchScope = "song";
inline constexpr std::string_view kLastBranchKey = "last_branch";

// Records `branch` as the last viewed branch. Errors: ws.switch.unknown (no such branch), ws.service.read_only, ws.store.*.
Status recordLastBranch(WorkspaceService& service, const BranchId& branch);

struct ReopenView {
    BranchRecord branch;     // the branch to open
    bool lastViewed = false; // true: the recorded branch; false: main
    std::string message;     // the sentence the studio shows
};
// Read-only. Errors: ws.service.branch (the song has no main branch), ws.store.*.
Result<ReopenView> reopenBranch(WorkspaceService& service);

}  // namespace mg::ws
