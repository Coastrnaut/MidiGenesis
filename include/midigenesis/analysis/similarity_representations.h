#pragma once
// MG-743 (R6-219): near-duplicate representations of the one shared detector library. Three exact set representations
// of a song, a track or a tick span, built on the MG-687 all-voices line extraction (motif_search.h voiceLines):
//   interval - n-grams of steps (pitch interval clamped to +/-12, MG-270 inter-onset-ratio class); transposition- and
//              tempo-invariant, rhythm-sensitive;
//   contour  - n-grams of step directions (down, same, up); transposition- and rhythm-invariant;
//   onset    - per track, the onset pattern (offsets on a 480-per-quarter grid) of the w bars that start at each onset;
//              pitch-free, so transposition- and voicing-invariant, rhythm-sensitive.
// Comparison is exact set resemblance and containment (Broder 1997). Every result names representation, n, unit and
// version. The album duplication screen (MG-695), motif map (MG-703), duplicate guard (MG-746) and the selection
// distance query these functions and keep no n-gram code of their own. A similarity measurement, never a judgement of
// originality, overlap risk or merit. Contract:
// specs/743-mg-743-near-duplicate-representations-in-the-shared-det/contracts/similarity-representations.md.
// Qt-free, offline, deterministic.
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSimilarityReprVersion = "mg-743/1";

enum class SimRepr { Interval, Contour, Onset };
const char* simReprName(SimRepr r);                          // interval | contour | onset
std::optional<SimRepr> simReprFromName(std::string_view name);
const char* simReprUnit(SimRepr r);                          // steps | bars
int simReprDefaultN(SimRepr r);                              // 6 | 6 | 2 (frozen before E32)
inline constexpr int kSimReprMinSteps = 2, kSimReprMaxSteps = 16;
inline constexpr int kSimReprMinBars = 1, kSimReprMaxBars = 8;
inline constexpr int kOnsetGrid = 480;                       // onset offsets are scaled to 480 ticks per quarter

enum class SimVoices { All, Top };                           // all voice lines, or top1 (the skyline) only
const char* simVoicesName(SimVoices v);                      // all | top

struct ReprSelection {
    int track = -1;                                          // -1: every pitched track; else a track index
    Tick spanStart = 0;                                      // half-open span [spanStart, spanEnd) of note onsets
    Tick spanEnd = std::numeric_limits<Tick>::max();
    SimVoices voices = SimVoices::All;
};

struct ReprSet {
    SimRepr repr = SimRepr::Interval;
    int n = 6;
    SimVoices voices = SimVoices::All;
    std::vector<std::vector<int>> grams;                     // sorted, distinct (exact)
    std::size_t windows = 0;                                 // windows that produced an element (with repeats)
    bool empty() const { return grams.empty(); }
};

struct ReprComparison {
    SimRepr repr = SimRepr::Interval;
    int n = 6;
    bool known = false;                                      // false when either set is empty
    std::size_t sizeA = 0, sizeB = 0, shared = 0;
    double resemblance = 0.0;                                // |A n B| / |A u B|
    double containmentAinB = 0.0;                            // |A n B| / |A|
    double containmentBinA = 0.0;                            // |A n B| / |B|
};

// n = 0 takes the default. Errors: simrepr.bad_n (steps 2..16, bars 1..8), simrepr.bad_track (index out of range or a
// drum/percussion track), simrepr.bad_span (end <= start).
Result<ReprSet> representation(const Composition& c, SimRepr repr, int n = 0, const ReprSelection& selection = {});

// Error: simrepr.mismatch (different representation or n).
Result<ReprComparison> compareRepresentations(const ReprSet& a, const ReprSet& b);

Json reprSetJson(const ReprSet& s);              // n, representation, size, unit, version, voices, windows
Json reprComparisonJson(const ReprComparison& c);  // ratios absent when known is false

}  // namespace mg::analysis
