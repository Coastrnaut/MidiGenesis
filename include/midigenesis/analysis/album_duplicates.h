#pragma once
// MG-746 (R6-102): the album near-duplicate guard with the intended-reuse exemption. Per pair of album songs it masks
// the notes of every declared bible-motif use (located by the MG-703 album motif map, no chance draws), then compares
// the masked songs with the MG-743 representations (interval, contour, onset; all voices): whole songs by resemblance
// and track spans (one pitched track inside one section, or an 8-bar span when a song declares no sections) by the
// larger containment. Flags are raised against provisional thresholds per representation. The MG-669 near-literal
// top-line screen (R6-008) is reported beside each pair as the reference detector and never votes. The guard keeps no
// sequence-matching code of its own: every set and every comparison comes from the shared detector library. A
// similarity measurement, never a judgement of originality, copyright or merit. Qt-free, offline, deterministic.
// Contract: specs/746-mg-746-album-near-duplicate-guard-with-intended-reuse-e/contracts/album-duplicates.md.
// MG-4196: the stored verdict keeps its meaning; a pair whose flags are all contour flags gets the level worth_a_look,
// and a prime-form bible-motif use that FOLLOW HARMONY bent (fragmented, all notes in the motif's rhythm, at least half
// at the transposition, the rest within 2 semitones) is masked as "bent". The new keys are written only when they apply,
// so every other report keeps its bytes. Contract: specs/4196-mg-4196-album-duplicates-fewer-false-alarms/contracts/.
#include <array>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/analysis/reprise_mark.h"
#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kAlbumDupSchema = "mg.album.duplicates/1";
inline constexpr const char* kAlbumDupVersion = "mg-746/1";
inline constexpr const char* kAlbumDupHintsVersion = "mg-4196/1";  // detector.hints_version, only with a level or a bent use
inline constexpr int kDupBentSemitones = 2;  // FOLLOW HARMONY moves a note to the nearest chord tone, at most 2 semitones
inline constexpr std::size_t kDupMinSpanSet = 8;  // both span sets need at least this many distinct elements
inline constexpr int kDupSpanBars = 8;            // span length when a song declares no sections

struct DupThreshold {
    SimRepr repr = SimRepr::Interval;
    double whole = 1.0;  // whole-song resemblance threshold (inclusive)
    std::optional<double> span;  // track-span containment threshold (inclusive); none: spans measured, never flagged
    std::string spanNote;        // why a representation raises no span flag (empty when it does)
};

// The provisional thresholds (status "provisional", version kAlbumDupVersion), interval, contour, onset in that order.
const std::vector<DupThreshold>& albumDupThresholds();

struct MaskedSpan {
    std::string song;
    std::string motif;
    std::string track;
    std::string voice;
    int bar = 1, barLast = 1;  // 1-based
    std::size_t notes = 0;     // notes removed
    std::string kind = "whole";  // MG-4196: whole | bent (JSON "kind" only for bent)
};

struct DupSpanRef {
    std::string track;
    std::string label;  // section label, else type, else "bars A-B"
    int bar = 1, barLast = 1;
};

struct DupFlag {
    std::string kind;  // whole | span
    SimRepr repr = SimRepr::Interval;
    int n = 0;
    double threshold = 0.0;
    double value = 0.0;
    std::string direction;  // a_in_b | b_in_a (span only)
    std::size_t sizeA = 0, sizeB = 0, shared = 0;  // distinct elements of each side and in common
    std::optional<DupSpanRef> spanA, spanB;
};

struct DupScreenSide {
    std::string outcome;  // hit | clear | not_compared (MG-5009: nothing in the pair fits a rule)
    double maxOverlap = 0.0;
    std::vector<std::string> hitTracks;  // candidate tracks with a hit by overlap or by the exact run (sorted, distinct)
};

struct DupPair {
    std::string a, b;  // album order
    std::vector<ReprComparison> whole;  // interval, contour, onset
    std::size_t spansCompared = 0, spansTooSmall = 0;
    std::array<std::optional<double>, 3> spanMax{};  // largest track-span value per representation (diagnostic)
    std::vector<DupFlag> flags;
    DupScreenSide screenAB, screenBA;  // reference: a screened against b, b against a
    std::string verdict;               // flagged | clear
    std::string level;                 // MG-4196: worth_a_look (every flag is a contour flag) or empty
};

struct DupMotifStatus {
    std::string name;
    std::string status;  // searched | not_searchable
    std::string reason;
};

// MG-3338: what the guard found for one reprise mark. A mark covers a flag when that flag (same kind, representation and
// spans) is no longer raised after the notes starting inside the two marked passages are taken out, and the two passages,
// compared alone, reach the limit of its representation. Statuses:
//   honoured      the mark covers the flags listed in `covered`; they no longer count for the pair
//   not_in_notes  the passages do not hold the shared material (or a part or the bars are not in the song); see located
//   too_short     a passage has fewer than kDupMinSpanSet groups in the representation needed: unknown, nothing is lifted
//   not_covering  the passages share their material, but no flag goes away
//   unused        the pair has no flag, or one of the songs is not made yet
//   stale         the album has no track with one of the ids
struct CoveredFlag {
    DupFlag flag;
    bool fewGroupsLeft = false;  // gone only because fewer than kDupMinSpanSet groups are left in a span
    bool withOtherMarks = false; // gone only when the other marks of the pair are taken out, too
};
struct PassageReading {
    SimRepr repr = SimRepr::Interval;
    std::size_t groupsFrom = 0, groupsTo = 0;
    std::optional<double> value;  // larger containment; absent when a passage has fewer than kDupMinSpanSet groups
    double limit = 0.0;           // span limit, else (onset) the whole-song limit
};
struct LocatedSpan {
    SimRepr repr = SimRepr::Interval;
    DupSpanRef from, to;  // the guard's own spans; they may be longer than the passage
};
struct RepriseMarkResult {
    RepriseMark mark;
    std::string status;
    std::string reason;  // empty when honoured
    std::vector<PassageReading> passages;
    std::vector<CoveredFlag> covered;
    std::vector<LocatedSpan> located;  // not_in_notes only
};

struct AlbumDupReport {
    std::string verdict;  // flagged | clear | too_few_songs
    std::string level;    // MG-4196: worth_a_look (flagged, and every flagged pair is worth a look) or empty
    std::vector<DupMotifStatus> motifs;
    std::vector<MaskedSpan> masked;
    std::vector<std::string> notMeasured;
    std::vector<DupPair> pairs;
    std::vector<RepriseMarkResult> repriseMarks;  // MG-3338: one per mark given, in the order given
};

// Removes from `song` the notes of each whole-use occurrence (type not fragmented): the notes of the occurrence's
// voice line (voiceLines of its track) with onset in [startTick, endTick), the first note of equal onset and pitch
// each. Appends one masked span per occurrence to `masked` (song id `songId`, motif `motif`) when given.
Composition maskMotifOccurrences(const Composition& song, const std::vector<AlbumMotifOccurrence>& occurrences,
                                 const std::string& songId = {}, const std::string& motif = {},
                                 std::vector<MaskedSpan>* masked = nullptr);

// Errors: those of the motif map and the representations (development.*, simrepr.*); no codes of its own.
Result<AlbumDupReport> albumDuplicates(const std::vector<AlbumSongInput>& songs,
                                       const std::vector<AlbumMotifInput>& bibleMotifs,
                                       const std::vector<RepriseMark>& marks = {});

Json albumDuplicatesJson(const AlbumDupReport& report);

}  // namespace mg::analysis
