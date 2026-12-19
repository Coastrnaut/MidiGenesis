#pragma once
// MG-1612 branch from a favourite (contract: specs/1612-mg-1612-song-workspace-musician-create-part-1-of-2-part-5/
// contracts/favourite-branch.md). A favourite is a named version (MG-380). Creating an alternative from it (MG-381)
// makes the new branch the session view's active branch, and leaves the playback alone: the shared transport state is
// only read (owner, material key, position, loop, play state and event log stay as they were), so the take that is
// playing keeps playing. Only the branch record and its event are written. On a refusal the view is unchanged and
// nothing is written. The view is session state, never stored in the song history. Part of mg_core: no Qt.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/core/transport.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct SessionView {
    std::string branch;  // active branch name (shown in the window)
    BranchId branchId;   // active branch id
};

struct FavouriteBranchResult {
    BranchRecord branch;                  // the new alternative, head = the favourite version
    SessionView view;                     // the view after the action (active = the new branch)
    transport::TransportSnapshot playing; // the playback as it is (unchanged by the action)
};

// Errors: those of WorkspaceService::createBranchFromVersion (ws.version.unknown, ws.version.content, ws.version.name,
// ws.service.name, ws.service.read_only, ws.service.revision, ...). `view` changes only on success.
Result<FavouriteBranchResult> branchFromFavourite(WorkspaceService& service, SessionView& view, const transport::TransportState& playback,
                                                  std::string_view versionName, std::string branchName, const Actor& caller);

}  // namespace mg::ws
