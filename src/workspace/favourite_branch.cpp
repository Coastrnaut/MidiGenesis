// MG-1612 branch from a favourite. See midigenesis/workspace/favourite_branch.h.
#include "midigenesis/workspace/favourite_branch.h"

#include <utility>

namespace mg::ws {

Result<FavouriteBranchResult> branchFromFavourite(WorkspaceService& service, SessionView& view, const transport::TransportState& playback,
                                                  std::string_view versionName, std::string branchName, const Actor& caller) {
    auto created = service.createBranchFromVersion(std::move(branchName), BranchKind::Alternative, versionName, caller);
    if (!created) return created.error();
    view = SessionView{created->name, created->id};
    return FavouriteBranchResult{std::move(created).take(), view, playback.snapshot()};
}

}  // namespace mg::ws
