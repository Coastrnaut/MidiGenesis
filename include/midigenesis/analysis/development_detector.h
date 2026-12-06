#pragma once
// MG-680 (R6-016): development detector. Given a song and a motif (the notes of a source passage), finds every place in
// the song's top voice where the motif recurs, exactly or developed, and names the type: exact, reharmonised,
// transposed, augmented, diminished, varied, re_rhythmed or fragmented, with location and size. Report schema
// midigenesis.r6.development_report.v1 (contract specs/680-mg-680-development-detector/contracts/development-report.md).
// Thresholds are fixed defaults (calibrated by E04, never tuned here). Top voice only; every voice of every pitched track:
// searchMotifAllVoices in motif_search.h (MG-687, R6-019), which runs this detector per voice line.
// Qt-free, offline, integer tick arithmetic only.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kDevelopmentReportSchema = "midigenesis.r6.development_report.v1";
inline constexpr int kDevelopmentMinMotifNotes = 3;
inline constexpr int kDevelopmentMaxMotifNotes = 64;

struct DevelopmentOptions {
    int minFragmentNotes = 2;      // a fragment keeps at least this many and fewer than all motif notes
    int onsetToleranceDiv = 4;     // varied: matched onsets within ppq / onsetToleranceDiv (a sixteenth) of the motif's
    int maxAddedPerNote = 1;       // varied: at most this many added notes before each motif note
    struct Fraction { int num; int den; };
    int stretchMaxDen = 4;                 // augmented/diminished: ratio num/den with den <= stretchMaxDen
    Fraction minStretch{1, 4};             // ratio >= 1/4
    Fraction maxStretch{4, 1};             // ratio <= 4/1
    int stretchTickTolerance = 2;          // augmented/diminished: integer rounding tolerance per onset and end (ticks)
};

// A candidate reading that overlapped a stronger occurrence and lost the overlap resolution (FR-005); kept so that a
// weaker but real development (e.g. a fragment next to a longer chance match) is still reported.
struct DevelopmentAlternative {
    std::string type;
    Tick startTick = 0, endTick = 0;
    int semitones = 0;
    int matchedNotes = 0;
};

struct DevelopmentOccurrence {
    std::string type;  // one of developmentTypes()
    bool source = false;
    std::string track;
    std::int64_t trackId = 0;
    int bar = 1, beat = 1, barLast = 1;  // 1-based
    Tick startTick = 0, endTick = 0;
    int semitones = 0;
    int matchedNotes = 0, motifNotes = 0;
    std::string ratio;     // augmented/diminished: "num/den"
    int addedNotes = 0;    // varied
    int keptNotes = 0;     // fragmented
    int motifOffset = 0;   // fragmented: index of the first kept motif note
    std::vector<DevelopmentAlternative> alternatives;  // losing overlapping candidates, by start then type order
};

struct DevelopmentReport {
    int trackIndex = -1;
    std::string track;
    std::int64_t trackId = 0;
    int motifNotes = 0;
    Tick motifStart = 0, motifEnd = 0;
    int onsetToleranceTicks = 0;
    std::vector<DevelopmentOccurrence> occurrences;  // ordered by startTick
};

// The eight type names in precedence order (used to resolve overlapping candidates with equal matched notes).
const std::vector<std::string>& developmentTypes();

// Errors: development.bad_motif (fewer than 3 or more than 64 notes after keeping the highest note per onset),
// development.no_top_voice (no pitched track).
Result<DevelopmentReport> detectDevelopments(const Composition& song, const std::vector<Note>& motif,
                                             const DevelopmentOptions& options = {});

Json developmentReportJson(const DevelopmentReport& report, const DevelopmentOptions& options = {});

}  // namespace mg::analysis
