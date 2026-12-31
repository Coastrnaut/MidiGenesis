#pragma once
// MG-4772: a caller who sends a whole score, plan or album can say which version it was made from. Content from another version is refused,
// and the refusal names what would be lost. The version is an argument of the route and never part of the content.
// Contract: specs/4772-mg-4772-made-from-version/contracts/made-from.md. Qt-free. Reads only.
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// `madeFrom` is a revision token or id of the head's branch. `score` is the score that was sent; null when a plan was sent. Fine when the
// version has the same content as the head. Otherwise ws.service.stale; ws.service.revision when the branch has no such version.
Status checkMadeFrom(WorkspaceService& service, const Snapshot& head, std::string_view madeFrom, const Composition* score);

// `revisions` as AlbumService::history gives them, oldest first. Errors: ws.album.stale, ws.album.token, ws.album.none.
Status checkAlbumMadeFrom(const std::vector<AlbumRevision>& revisions, std::string_view madeFrom);

}  // namespace mg::ws
