#pragma once
// MG-1233: the MG-264 groove descriptors next to what the same parts give when they are paired at random, and next to the
// documented range of the song's style where one exists. One shuffle keeps the first part; in every other part each bar
// gets the content of a randomly drawn bar of the same meter, rotated inside the bar by a random whole number of
// sixteenths. Swapping bars alone would return the value on loop-based music, where all bars are alike. The descriptors
// themselves are unchanged. Coordination between parts against chance, not groove quality. Read-only, seeded,
// deterministic, offline, Qt-free. Contract:
// specs/1233-mg-1233-groove-descriptors-with-a-shuffled-pairing-baseline/contracts/groove-baseline.md.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kGrooveBaselineSchema = "mg.groove_baseline/1";

struct GrooveBaselineOptions {
    int shuffles = 200;  // values below 1 give no baseline
    std::uint64_t seed = 20261212;
};

// All numbers on the normalized scale of MetricValue::value.
struct ShuffledBaseline {
    double mean = 0.0;
    double low = 0.0;   // 2.5% point of the draws (nearest rank)
    double high = 0.0;  // 97.5% point
    double shareAtOrAbove = 0.0;  // share of draws at or above the value
    int drawsCounted = 0;         // draws in which the descriptor was known
};

struct GrooveReference {
    StyleTarget target;
    TargetFit fit = TargetFit::Unknown;
};

struct GrooveBaselineEntry {
    MetricValue metric;  // the observed value, as in the registry report
    std::string direction;
    std::optional<ShuffledBaseline> baseline;
    std::string baselineReason;  // why there is no baseline
    std::optional<GrooveReference> reference;
    std::string referenceReason;  // why there is no reference
};

struct GrooveBaselineReport {
    GrooveBaselineOptions options;
    std::vector<GrooveBaselineEntry> entries;  // the groove family in registry order
};

GrooveBaselineReport grooveBaseline(const Composition& c, const GrooveBaselineOptions& options = {});
// The song of one shuffle (draw 0, 1, ...): what the baseline is computed on.
Composition shuffledPairing(const Composition& c, std::uint64_t seed, int draw);
Json grooveBaselineJson(const GrooveBaselineReport& report);

}  // namespace mg::analysis
