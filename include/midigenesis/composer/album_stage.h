#pragma once
// MG-1161: the album stage record "mg.album.stage/1", one compact text per album revision: the album's one bible, a
// receipt per song (declared values, realised facts, the bible it was made under) and the seams between songs.
// Contract: specs/1161-mg-1161-album-stage-contract/contracts/album-stage-record.md. Declared and realised facts only, no
// quality claim. Part of mg_core: no Qt, no network, no file I/O.
// MG-3823: version 2 adds the titles, the hook fingerprints and the result of each declared key relation.
// Data model: specs/3823-mg-3823-album-stage-command/data-model.md.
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
    std::string bibleSha256;               // the bible the song was made under
    int tempo = 120;                       // declared
    std::string key;                       // declared
    std::optional<RealisedSong> realised;  // absent = "missing"
    std::string title;                     // version 2: declared
    bool operator==(const SongReceipt&) const = default;
};
struct StageRecord {
    int version = 1;  // 1 or 2
    std::string albumRevision, binarySha256;
    Bible bible;
    std::vector<SongReceipt> songs;         // album order
    std::vector<std::string> keyRelations;  // one per seam: the declared relation or "undeclared"
    bool operator==(const StageRecord&) const = default;
};

std::string bibleSha256(const Bible& b);  // SHA-256 of the canonical bible text

// `scores` parallel to a.tracks (nullptr = the song has no realisation). Errors: those of validateAlbum,
// ws.album.metrics (sizes) and ws.album.bible (a motif that does not resolve).
Result<StageRecord> buildStageRecord(const Album& a, std::string albumRevision, std::string binarySha256,
                                     const std::vector<const Composition*>& scores);
// Turns a record just built from the same `a` and `scores` into version 2. Errors: ws.album.bible, ws.album.metrics.
Status addStageFacts(StageRecord& r, const Album& a, const std::vector<const Composition*>& scores);
// holds | violated | undeclared (no relation, or "free") | missing (a song without a realisation), for seam i (0-based):
// the last key of the first song against the first key of the next one.
std::string seamKeyOutcome(const StageRecord& r, std::size_t i);

// Every field of a version 2 record in plain words. A path joins the names with '.', a list is "name[]".
struct StageField {
    std::string path, meaning;
};
const std::vector<StageField>& stageRecordFields();

std::string stageRecordText(const StageRecord& r);  // the one canonical text, with its sha256
// Errors: album_stage.truncated, unknown_version, missing_bible, duplicate_bible, duplicate_field, digest_mismatch,
// other_bible, not_canonical. Nothing is returned from a refused record.
Result<StageRecord> readStageRecord(std::string_view text);

}  // namespace mg::album
