#pragma once
// MG-1419: located album findings (mg.album.findings/1). Every finding names its track, its seam and what it is about,
// from three existing checks and no rule of its own:
//   palette        - a pitched part whose program is not a bible palette program (MG-695 checkAlbumConstraints);
//   reprise        - a whole use (type not fragmented) of a bible motif in a track after the first track, in album order,
//                    with a whole use of that motif (MG-703 album motif map); left to the author, never a duplicate;
//   near_duplicate - a flagged pair of the MG-746 guard (bible-motif uses masked first), owned by the later track.
// Seam of a track at position k (1-based) of n: the join k-1 (track k-1 -> track k) for k >= 2, the join 1 (track 1 ->
// track 2) for the first track, none for a one-track album ("no seam (one track)"). Order: position, kind (palette,
// reprise, near_duplicate), bar, part. Advisory and read-only: guards, not quality judgements. Contract:
// specs/1419-mg-1419-album-musician-measure/contracts/studio-album-findings.md. Qt-free, offline, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::album {

inline constexpr const char* kAlbumFindingsSchema = "mg.album.findings/1";
inline constexpr const char* kNoSeamNote = "no seam (one track)";

struct FindingSeam {
    std::string from, to;  // adjacent track ids in album order
    int join = 1;          // 1-based: join k is between positions k and k+1
};

struct AlbumFinding {
    std::string kind;  // palette | reprise | near_duplicate
    std::string track;
    int position = 1;  // 1-based
    std::optional<FindingSeam> seam;
    std::string statement;
    // palette
    std::string part;  // song track name (palette and reprise)
    int program = 0;
    std::vector<int> palettePrograms;
    // reprise
    std::string motif, voice, form, type, firstTrack;
    int bar = 0, barLast = 0, semitones = 0;
    // near_duplicate
    std::string otherTrack, representation, flagKind;
    double value = 0.0, threshold = 0.0;
    std::optional<std::string> span, otherSpan;  // "<track> <label> bars A-B"
};

struct AlbumFindings {
    std::vector<AlbumFinding> findings;
    std::size_t palette = 0, reprise = 0, nearDuplicate = 0;
    std::vector<std::string> notMeasured;  // track ids without a song version
    std::vector<std::pair<std::string, std::string>> motifs;  // name, searched | not_searchable
};

// `scores` parallel to a.tracks (nullptr: no song version); `motifs` are the bible motifs as notes (album order of
// a.bible.motifs). Errors: those of the three checks (ws.album.metrics, development.*, simrepr.*).
Result<AlbumFindings> albumFindings(const Album& a, const std::vector<const Composition*>& scores,
                                    const std::vector<analysis::AlbumMotifInput>& motifs);
Json albumFindingsJson(const AlbumFindings& f);

}  // namespace mg::album
