#pragma once
// MG-1161: the album stage record "mg.album.stage/1", one compact text per album revision: the album's one bible, a
// receipt per song (declared values, realised facts, the bible it was made under) and the seams between songs.
// Contract: specs/1161-mg-1161-album-stage-contract/contracts/album-stage-record.md. Declared and realised facts only, no
// quality claim. Part of mg_core: no Qt, no network, no file I/O.
// MG-3823: version 2 adds the titles, the hook fingerprints and the result of each declared key relation.
// Data model: specs/3823-mg-3823-album-stage-command/data-model.md.
// MG-4117: version 3 names per song the version that was measured and the bible of the album revision that stored it
// (or "unknown"), and the head album revision. Data model: specs/4117-mg-4117-album-stage-names-versions/data-model.md.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::album {

inline constexpr const char* kAlbumStageSchema = "mg.album.stage/1";
inline constexpr const char* kAlbumStageSchema2 = "mg.album.stage/2";
inline constexpr const char* kAlbumStageSchema3 = "mg.album.stage/3";
inline constexpr const char* kStageSongsRead = "newest version of each song";  // version 3: songs_read
inline constexpr const char* kStageBibleUnknown = "unknown";                     // version 3: a bible that is not known

struct RealisedSong {
    double tempoStart = 0.0, tempoEnd = 0.0;  // BPM at the first tick and at the end of the song
    std::vector<std::string> keys;            // the key, then each key change, e.g. "D major"
    std::vector<int> programs;                // sorted unique programs of the pitched parts
    std::vector<std::string> motifs;          // bible motifs found in the song, bible order
    std::string title;                        // version 2: the title stored in the song
    std::vector<std::string> hooks;           // version 2: hook fingerprints, most stated first (at most 4)
    bool operator==(const RealisedSong&) const = default;
};
struct SongReceipt {
    std::string id;
    std::string bibleSha256;               // the bible the song was made under; version 3 may say kStageBibleUnknown
    int tempo = 120;                       // declared
    std::string key;                       // declared
    std::optional<RealisedSong> realised;  // absent = "missing"
    std::string title;                     // version 2: declared
    std::optional<std::string> songVersion;  // version 3: "rev_..." measured; only when realised
    bool operator==(const SongReceipt&) const = default;
};
struct StageRecord {
    int version = 1;  // 1, 2 or 3
    std::string albumRevision, binarySha256;
    Bible bible;
    std::vector<SongReceipt> songs;         // album order
    std::vector<std::string> keyRelations;  // one per seam: the declared relation or "undeclared"
    std::string albumHead;                  // version 3: token of the newest album revision when written
    bool operator==(const StageRecord&) const = default;
};

std::string bibleSha256(const Bible& b);  // SHA-256 of the canonical bible text

// `scores` parallel to a.tracks (nullptr = the song has no realisation). Errors: those of validateAlbum,
// ws.album.metrics (sizes) and ws.album.bible (a motif that does not resolve).
Result<StageRecord> buildStageRecord(const Album& a, std::string albumRevision, std::string binarySha256,
                                     const std::vector<const Composition*>& scores);
// Turns a record just built from the same `a` and `scores` into version 2. Errors: ws.album.bible, ws.album.metrics.
Status addStageFacts(StageRecord& r, const Album& a, const std::vector<const Composition*>& scores);
// MG-4117: where each song version came from. version absent: the track has no song; bibleSha256 absent: unknown.
struct SongSource {
    std::optional<std::string> version;
    std::optional<std::string> bibleSha256;
};
// `history`: every album revision, oldest first. `versions` parallel to a.tracks: the measured song version ("" = none).
// The bible of a version is the bible of the first revision whose track with the same id stores it as song.revision.
std::vector<SongSource> songSources(const std::vector<const Album*>& history, const Album& a, const std::vector<std::string>& versions);
// Turns a version 2 record into version 3: each realised song names its version and its bible (absent = unknown); a
// missing song keeps the record's bible. Errors: ws.album.metrics (not version 2, sizes, a realised song without version).
Status addStageVersions(StageRecord& r, const std::vector<SongSource>& sources, std::string albumHead);
// holds | violated | undeclared (no relation, or "free") | missing (a song without a realisation), for seam i (0-based):
// the last key of the first song against the first key of the next one.
std::string seamKeyOutcome(const StageRecord& r, std::size_t i);

// Every field of a version 3 record in plain words. A path joins the names with '.', a list is "name[]".
struct StageField {
    std::string path, meaning;
};
const std::vector<StageField>& stageRecordFields();

std::string stageRecordText(const StageRecord& r);  // the one canonical text, with its sha256
// Errors: album_stage.truncated, unknown_version, missing_bible, duplicate_bible, duplicate_field, digest_mismatch,
// other_bible, not_canonical. Nothing is returned from a refused record.
Result<StageRecord> readStageRecord(std::string_view text);

}  // namespace mg::album
