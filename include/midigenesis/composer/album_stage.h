#pragma once
// MG-1161: the album stage record "mg.album.stage/1", one compact text per album revision: the album's one bible, a
// receipt per song (declared values, realised facts, the bible it was made under) and the seams between songs.
// Contract: specs/1161-mg-1161-album-stage-contract/contracts/album-stage-record.md. Declared and realised facts only, no
// quality claim. Part of mg_core: no Qt, no network, no file I/O.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::album {

inline constexpr const char* kAlbumStageSchema = "mg.album.stage/1";

struct RealisedSong {
    double tempoStart = 0.0, tempoEnd = 0.0;  // BPM at the first tick and at the end of the song
    std::vector<std::string> keys;            // the key, then each key change, e.g. "D major"
    std::vector<int> programs;                // sorted unique programs of the pitched parts
    std::vector<std::string> motifs;          // bible motifs found in the song, bible order
    bool operator==(const RealisedSong&) const = default;
};
struct SongReceipt {
    std::string id;
    std::string bibleSha256;               // the bible the song was made under
    int tempo = 120;                       // declared
    std::string key;                       // declared
    std::optional<RealisedSong> realised;  // absent = "missing"
    bool operator==(const SongReceipt&) const = default;
};
struct StageRecord {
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
std::string stageRecordText(const StageRecord& r);  // the one canonical text, with its sha256
// Errors: album_stage.truncated, unknown_version, missing_bible, duplicate_bible, duplicate_field, digest_mismatch,
// other_bible, not_canonical. Nothing is returned from a refused record.
Result<StageRecord> readStageRecord(std::string_view text);

}  // namespace mg::album
