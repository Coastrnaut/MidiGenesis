#pragma once
// MG-749 (R6-162): explanation consistency of the independent critic across repeats and seeds. Findings should change
// only when the facts they cite change: (a) repeat identity, (b) flips of slices whose local value is unchanged between
// two scores of the same plan (caused by the song-median normalisation of the metric localisation; reported as a
// property of the typicality design, not a defect), (c) stability of the mock commentary's statement map across mock
// seeds. Offline, 0 USD; the mock is a pipeline check labelled `mock`. Qt-free.
// Design: specs/749-mg-749-explanation-consistency-across-seeds-and-repeats/plan.md D1-D6.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

inline constexpr const char* kConsistencySchema = "mg.critique.consistency/1";
inline constexpr double kConsistencyPrecision = 0.005;
inline constexpr double kConsistencyThreshold = 0.15;

struct ConsistencySlice {
    std::string metric;
    std::string kind;  // bar | track | phrase
    int bar = 1;       // 1-based
    int bars = 1;
    int track = -1;    // -1 = all tracks
    bool known = false;
    double value = 0.0;
    bool flagged = false;
};

struct MetricCounts {
    std::string metric;
    int unchanged = 0;
    int flips = 0;
};

struct PairComparison {
    std::vector<MetricCounts> perMetric;  // sorted by metric id
    int unchanged = 0;
    int flips = 0;
};

// Pure comparison (plan D1).
PairComparison compareSlices(const std::vector<ConsistencySlice>& a, const std::vector<ConsistencySlice>& b,
                             double precision = kConsistencyPrecision);

// The critic's localisation slices of `metrics` (empty = the critic's default metrics) at `threshold` (plan D2).
std::vector<ConsistencySlice> criticSlices(const Composition& score, const std::vector<std::string>& metrics = {},
                                           double threshold = kConsistencyThreshold);
PairComparison compareScores(const Composition& a, const Composition& b);

// MG-2707: a bar whose critic finding was reclassified between two versions although its own measurement did not change
// (both local values known and within `precision`, flagged state different, the song reference - the typical bar value of
// the localisation - known in both). Symbolic measurements only.
struct ReclassifiedBar {
    std::string metric;
    int bar = 1;  // 1-based
    double value = 0.0;
    double referenceBefore = 0.0, referenceAfter = 0.0;
    bool flaggedBefore = false, flaggedAfter = false;
    std::string explanation;  // "local value unchanged; the song reference moved from <before> to <after>" (4 decimals)
    bool operator==(const ReclassifiedBar&) const = default;
};
// Bar slices of the critic's default metrics at kConsistencyThreshold; ordered by metric, then bar.
std::vector<ReclassifiedBar> reclassifiedBars(const Composition& before, const Composition& after,
                                              double precision = kConsistencyPrecision);

struct RepeatIdentity {
    bool identical = true;
    std::string firstDifference;  // "" | "finding <i>" | "statement_map"
};
RepeatIdentity repeatIdentity(const Composition& score);

// The mock commentary's statement map under one mock seed: sorted "metric|bars|track|label" entries (plan D4).
std::vector<std::string> mockStatementMap(const Composition& score, std::uint64_t mockSeed);

struct MockStability {
    std::vector<std::uint64_t> seeds;  // 1..5
    int mapsDiffering = 0;             // maps differing from the first seed's
};
MockStability mockMapStability(const Composition& score);

Json pairComparisonJson(const PairComparison& p);
Json repeatIdentityJson(const RepeatIdentity& r);
Json mockStabilityJson(const MockStability& m);

}  // namespace mg::orch
