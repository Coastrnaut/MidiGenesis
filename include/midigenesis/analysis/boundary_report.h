#pragma once
// MG-1422 (album, musician: present, part 2): the boundary report of a song. Contract:
// specs/1422-mg-1422-album-musician-present-part-2-of-2/contracts/studio-album-boundaries.md.
//  - Declared boundaries are the section boundaries of the frozen MG-756 seam report (every section start after tick 0,
//    distinct, in bar order), each with its six seam measures as that report gives them (unchanged) and the
//    checkerboard novelty of the MG-266 novelty curve at the boundary's own first bar (curve index bar - 1; null when the
//    curve has no point there, never 0).
//  - Proposed boundaries: bars where the curve has a local peak (greater than each neighbouring curve value; the first
//    and last points have one neighbour; a run of equal values within kBoundaryPlateauTolerance is one peak at its first
//    bar), the novelty is at least kBoundaryProposalThreshold and every declared
//    boundary is at least kBoundaryProposalMinDistance bars away. Suggestions only.
//  - One list in bar order, numbered from 1. Selecting entry k gives the MG-501 loop region of bar b with `around` bars
//    before and `around - 1` after (bars b - around .. b + around - 1, clamped) and an excerpt of exactly those bars
//    (analysis::cutBars: notes starting inside, time 0 at the range start).
// Descriptions of the music, not quality judgements. Qt-free, offline, deterministic; adds no metric registry row.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/loop_region.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kBoundaryReportSchema = "mg.boundary_report/1";
inline constexpr double kBoundaryProposalThreshold = 0.25;
inline constexpr int kBoundaryProposalMinDistance = 2;
inline constexpr double kBoundaryPlateauTolerance = 1e-9;
inline constexpr int kBoundaryAroundDefault = 2;
inline constexpr int kBoundaryAroundMax = 8;
inline constexpr const char* kBoundaryReportStatement = "suggestions and descriptions, not changes or quality judgements";

struct BoundaryEntry {
    int index = 0;                      // 1-based position in the list
    std::string kind = "declared";      // declared | proposed
    int bar = 1;                        // 1-based first bar after the boundary
    std::string sectionBefore, sectionAfter;  // declared only
    std::optional<double> novelty;      // null: no curve point at this bar
    // declared only: the seam measures (id -> value), unknown ones (id -> reason), the cadence subtype ("" unknown)
    std::vector<std::pair<std::string, double>> seamValues;
    std::vector<std::pair<std::string, std::string>> seamUnknown;
    std::string cadenceSubtype;
    std::optional<int> nearestDeclared;  // proposed only: bars to the nearest declared boundary (null without any)
};

struct BoundaryReport {
    int bars = 0;           // song bars (notes and sections)
    int analysedBars = 0;   // the last song bar the novelty curve reads (last curve bar + 1); 0 without a curve
    std::vector<std::pair<int, double>> curve;  // (1-based bar, novelty)
    std::vector<BoundaryEntry> boundaries;      // bar order
    int declared = 0, proposed = 0;
};

BoundaryReport boundaryReport(const Composition& song);
// The proposal peak rule on a curve of {bar, novelty} in bar order: the first bar of every local peak (a plateau of
// equal values counts once) whose novelty is at least `threshold`. The distance rule is applied by boundaryReport.
std::vector<int> noveltyPeakBars(const std::vector<std::pair<int, double>>& curve, double threshold = kBoundaryProposalThreshold);
Json boundaryReportJson(const BoundaryReport& r);  // canonical, schema mg.boundary_report/1

struct BoundaryPlayRange {
    int index = 0, bar = 1, around = kBoundaryAroundDefault;
    bool clamped = false;
    transport::LoopRegion region;  // contextFromBar..contextToBar is the range played
};
// Errors: analysis.boundary.select (k outside 1..n), analysis.boundary.around (around outside 1..8).
Result<BoundaryPlayRange> boundaryPlayRange(const Composition& song, const BoundaryReport& r, int k, int around = kBoundaryAroundDefault);
Json boundaryPlayRangeJson(const BoundaryPlayRange& p);
// The bars of the range as a song of its own starting at time 0.
Composition boundaryExcerpt(const Composition& song, const BoundaryPlayRange& p);

}  // namespace mg::analysis
