#pragma once
// Album persistence (MG-629). Contract: specs/629-mg-629-album-layer/contracts/album-core.md. The album of a song
// workspace (one per workspace) is stored as append-only events of kind "album.committed" whose subject is the
// workspace id and whose payload holds the canonical album (schema "mg.album.revision/1"). Every change goes through
// the workspace store's single write transaction: the album head is re-read inside it and a change prepared against
// another revision is refused (ws.album.stale); only the person (or the system) may change the album
// (ws.album.not_permitted for assistants); a read-only workspace refuses (ws.service.read_only); every referenced
// track branch must exist (ws.album.branch). addTrack stores the track's song version (WorkspaceService::commit) and
// the album revision in ONE transaction (MG-561 hook). Reading verifies the revision chain and hashes
// (ws.album.corrupt). Never repairs or rewrites. Part of mg_core: no Qt, no network, no filesystem.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr const char* kAlbumCommittedEvent = "album.committed";
inline constexpr const char* kAlbumRevisionSchema = "mg.album.revision/1";

struct AlbumRevision {
    std::uint64_t number = 0;  // 1, 2, ...
    std::string hash;          // album::albumHash(album)
    std::optional<std::string> base;  // token of the previous revision
    std::string author;        // Actor label
    std::string reason;        // <= 2000 bytes
    UtcTime createdAt;
    EventId event;
    album::Album album;
    std::string token() const;  // "a<number>-<hash>"
};

struct AlbumTrackAdded {
    AlbumRevision album;
    BranchRecord branch;
    CommitResult song;
};

struct AlbumTrackSource {
    std::optional<Snapshot> snapshot;  // head of the track's branch (absent: no branch yet)
};

class AlbumService {
public:
    using Clock = std::function<UtcTime()>;
    explicit AlbumService(WorkspaceService& service, IdGenerator& ids = processIdGenerator(), Clock clock = {});

    // Current album (nullopt: none yet). Errors: ws.album.corrupt, ws.store.*.
    Result<std::optional<AlbumRevision>> head();
    // Every revision, oldest first.
    Result<std::vector<AlbumRevision>> history();
    // New revision of the whole album. baseToken "" only when no album exists yet. A change equal to the head is
    // refused (ws.album.noop). Errors: see header comment, album::validateAlbum errors, ws.service.text (reason).
    Result<AlbumRevision> commit(const album::Album& next, std::string_view baseToken, std::string reason, const Actor& caller);
    // Stores `envelope` as the first version of a new alternative branch "album-<track.id>" forked from main's head and,
    // in the same transaction as that version, the album revision in which the track with track.id (planned) gets the
    // branch and keeps its planned key, tempo and energy, or `track` is appended (its values are then also the plan).
    // MG-4154: either way the track's `song` holds key, tempo and energy of `track` and the new song version. The branch record itself is created just
    // before (its own transaction); on a later failure it remains without any version of its own.
    Result<AlbumTrackAdded> addTrack(std::string_view baseToken, album::Track track, RevisionEnvelope envelope, std::string reason,
                                     const Actor& caller);
    // Head snapshot of every track branch, album order.
    Result<std::vector<AlbumTrackSource>> trackSources(const album::Album& a);
    // MG-4154 (reading b): the plan entry of each track for lists (album::planEntryWith): a track stored before MG-4154 gets
    // its song's values read from its branch head; one whose song cannot be read is shown as planned. Parallel to a.tracks.
    std::vector<album::PlanEntry> planEntries(const album::Album& a);
    // Measured readings for tracks with a branch, planned readings otherwise (album order).
    Result<std::vector<album::TrackReadings>> readings(const album::Album& a);
    // Export inputs (album order) for album::exportBundle.
    Result<std::vector<album::ExportTrackInput>> exportInputs(const album::Album& a);

private:
    UtcTime now() const;
    WorkspaceService* svc_;
    IdGenerator* ids_;
    Clock clock_;
};

// Parses "a<number>-<hash>". Errors: ws.album.token.
Result<std::pair<std::uint64_t, std::string>> parseAlbumToken(std::string_view token);

}  // namespace mg::ws
