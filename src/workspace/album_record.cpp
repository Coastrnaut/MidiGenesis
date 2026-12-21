#include "midigenesis/workspace/album_record.h"

#include <algorithm>

#include "midigenesis/workspace/album_store.h"

namespace mg::ws {

const AlbumRecord::TrackPlace* AlbumRecord::trackOf(const std::string& branchId) const {
    for (const TrackPlace& t : tracks)
        if (!t.branch.empty() && t.branch == branchId) return &t;
    return nullptr;
}

Result<std::optional<AlbumRecord>> albumRecord(WorkspaceService& service) {
    using R = Result<std::optional<AlbumRecord>>;
    auto head = AlbumService(service).head();
    if (!head.ok()) return R(head.error());
    if (!head.value()) return std::optional<AlbumRecord>();
    const AlbumRevision& a = *head.value();
    AlbumRecord out;
    out.albumId = service.info().id.str();
    out.title = a.album.title;
    out.revision = a.number;
    for (const auto& t : a.album.tracks) out.tracks.push_back({t.id, t.title, static_cast<int>(out.tracks.size()) + 1, t.branch.value_or("")});
    return std::optional<AlbumRecord>(std::move(out));
}

Json albumOfBranch(const AlbumRecord& album, const std::string& branchId) {
    const AlbumRecord::TrackPlace* t = album.trackOf(branchId);
    if (!t) return Json();
    Json j = Json::object();
    j["id"] = Json(album.albumId);
    j["title"] = Json(album.title);
    j["track"] = Json(t->id);
    j["track_title"] = Json(t->title);
    j["position"] = Json(t->position);
    return j;
}

AlbumPlacesCheck checkAlbumPlaces(const AlbumRecord& album, const std::vector<AlbumPlace>& places) {
    AlbumPlacesCheck out;
    for (const AlbumPlace& p : places) {
        if (p.albumId.empty()) out.problems.push_back(p.kind + " '" + p.name + "' shows no album id");
        else if (p.albumId != album.albumId) out.problems.push_back(p.kind + " '" + p.name + "' shows the album id " + p.albumId + " instead of " + album.albumId);
    }
    for (const auto& t : album.tracks)
        if (!t.branch.empty() && std::none_of(places.begin(), places.end(), [&](const AlbumPlace& p) { return p.kind == "branch" && p.branch == t.branch; }))
            out.problems.push_back("the branch of track " + std::to_string(t.position) + " '" + t.title + "' is not listed");
    out.outcome = out.problems.empty() ? "consistent" : "different";
    return out;
}

}  // namespace mg::ws
