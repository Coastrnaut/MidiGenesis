#pragma once
// MG-3038: one album id wherever the album shows up. A workspace has one album; its id is the id of the workspace, which every stored
// album revision already names, so nothing new is stored. Contract:
// specs/3038-mg-3038-cap-arrangement-structure-album-record-eng/contracts/album-record.md. Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

struct AlbumRecord {
    struct TrackPlace {
        std::string id, title;
        int position = 1;    // 1-based, album order
        std::string branch;  // id of the song branch; empty while there is none
    };
    std::string albumId, title;
    std::uint64_t revision = 0;
    std::vector<TrackPlace> tracks;
    const TrackPlace* trackOf(const std::string& branchId) const;  // nullptr: the branch is no track of the current album
};

// nullopt: the workspace has no album. Errors: ws.album.corrupt, ws.store.*.
Result<std::optional<AlbumRecord>> albumRecord(WorkspaceService& service);
// {"id", "title", "track", "track_title", "position"} for a branch that is a track of the album, else null.
Json albumOfBranch(const AlbumRecord& album, const std::string& branchId);

struct AlbumPlace {
    std::string kind;     // branch | version | run
    std::string name;     // as a person sees it
    std::string branch;   // branch id (branch and version places)
    std::string albumId;  // the album id shown there; empty: none
};
struct AlbumPlacesCheck {
    std::string outcome;                // consistent | different
    std::vector<std::string> problems;  // each names the place
};
AlbumPlacesCheck checkAlbumPlaces(const AlbumRecord& album, const std::vector<AlbumPlace>& places);

}  // namespace mg::ws
