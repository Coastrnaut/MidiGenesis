#pragma once
// MG-2413 (extends MG-267): three read-only views over the five MG-267 development metrics. Contract:
// specs/2413-mg-2413-extends-mg-267-development-metrics/contracts/development-views.md.
//   - developmentSeedSensitivity: per-take values, changes from the first take, ranges and the seed-sensitive metrics
//     (candidate chooser).
//   - developmentNoveltySplit: melodic novelty (the registered development.novelty_ratio) and rhythmic novelty (the same
//     window rule on inter-onset intervals) as two separate values (variation report).
//   - refineShuffleCheck: whether a refined song still stays above a deterministic shuffled copy of itself, as the
//     original did (refine change report).
// No metric registry row is added and no metric value changes: every value comes from computeDevelopmentDescriptors.
// Measurements, never quality judgements. Qt-free, offline, deterministic.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr int kDevelopmentMaxTakes = 64;
inline constexpr std::size_t kDevelopmentMaxTakeLabel = 64;
inline constexpr std::uint64_t kDevelopmentShuffleSeed = 267;

struct DevelopmentTake {
    std::string label;  // 1..64 chars, unique within the set
    std::uint64_t seed = 0;
    Composition song;
};

struct DevelopmentSeedRow {
    std::string metric;                          // registry id, registry order
    std::vector<std::optional<double>> values;   // raw value per take; nullopt = unknown
    std::vector<std::optional<double>> changes;  // value - first take's value; nullopt when either is unknown
    std::optional<double> range;                 // max - min over known values; nullopt when none is known
    bool seedSensitive = false;                  // range > 1e-12, or the known state differs between takes
};

struct DevelopmentSeedSensitivity {
    std::vector<std::string> labels;
    std::vector<std::uint64_t> seeds;
    std::vector<DevelopmentSeedRow> rows;  // the five MG-267 metrics
    std::vector<std::string> sensitiveMetrics() const;
    std::string text() const;
};

// Errors: development.takes.count (fewer than 2 or more than 64 takes), development.takes.label (empty, longer than 64
// characters, or repeated).
Result<DevelopmentSeedSensitivity> developmentSeedSensitivity(const std::vector<DevelopmentTake>& takes);

struct NoveltySplit {
    std::optional<double> melodic;   // equals development.novelty_ratio raw
    std::optional<double> rhythmic;  // same rule on inter-onset intervals (exact ticks)
    int windows = 0;                 // later four-interval windows (n - 4), 0 when fewer than two windows
    std::string text() const;
};
NoveltySplit developmentNoveltySplit(const Composition& song);

// The MG-267 shuffled control: the melody line's pitches permuted by a SplitMix64(267) Fisher-Yates shuffle (identity
// rotated left by one); onsets, durations, velocities and all other notes are kept.
Composition developmentShuffledCopy(const Composition& song);
// Higher transformation diversity than its shuffled copy, or equal diversity and lower motif edit distance; nullopt when
// either metric is unknown for the song or its copy.
std::optional<bool> developmentAboveShuffled(const Composition& song);

enum class RefineShuffleOutcome { Kept, Lost, NotApplicable, Unknown };
const char* refineShuffleOutcomeName(RefineShuffleOutcome o);  // kept | lost | not_applicable | unknown

struct RefineShuffleCheck {
    std::optional<bool> originalAbove, refinedAbove;
    RefineShuffleOutcome outcome = RefineShuffleOutcome::Unknown;
    std::string reason;
    bool flagged() const { return outcome == RefineShuffleOutcome::Lost; }
    std::string text() const;
};
RefineShuffleCheck refineShuffleCheck(const Composition& original, const Composition& refined);

}  // namespace mg::analysis
