#pragma once
// MG-273 metric calibration. Style-specific target distributions of the symbolic registered metrics, derived from a
// labelled set of admissible reference pieces split into a calibration part and a held-out part before fitting.
// The built-in set is original synthetic material written for this project (no corpus, no copied music, no human
// ratings): bands describe those pieces, i.e. explicit stylistic assumptions made measurable, never real-world
// genre statistics or quality. The calibrated fit is a two-sided distance to the band (no maximize-everything
// objective). The MG-261 advisory table (styleTargets / interpretMetric) is unchanged. Qt-free, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

inline constexpr const char* kCalibrationSchemaVersion = "mg.calibration.v1";
inline constexpr std::size_t kCalibrationMinKnown = 5;   // fewer known calibration values -> insufficient
inline constexpr double kCalibrationBandMargin = 0.02;   // band = [q10 - m, q90 + m] clamped to 0..1
inline constexpr double kCalibrationFullSample = 30.0;   // confidence factor min(1, known / 30)

enum class CalibrationSplit { Calibration, HeldOut };
std::string splitName(CalibrationSplit s);  // "calibration", "held_out"

struct CalibrationReference {
    std::string id;          // unique across both splits
    std::string style;
    CalibrationSplit split = CalibrationSplit::Calibration;
    std::string provenance;  // non-empty statement of origin and admissibility
    Composition composition;
};

// Built-in reference set: styles common_practice, pop_rock, electronic; variants 0..11 per style; variant % 4 == 3
// is held-out. Every piece is labelled "synthetic original fixture (MG-273); not a corpus; no human ratings".
std::vector<CalibrationReference> syntheticCalibrationSet();

// MG-1888 richer set (version 2): every piece of syntheticCalibrationSet() followed by five fixed-rule variants of it
// ("thin", "dynamics", "length", "timing", "ending"), id "<source id>_<edit>", each in its source piece's split. The
// variants move note density, loudness, note length, timing, melodic contour and the ending, so that fewer bands are
// degenerate. Original synthetic material, no corpus. syntheticCalibrationSet() itself is unchanged.
inline constexpr const char* kRichCalibrationSetVersion = "mg.calibration.synthetic.v2";
std::vector<CalibrationReference> richCalibrationSet();

struct TargetDistribution {
    std::string style;
    std::string metricId;
    std::size_t total = 0;   // calibration pieces of the style
    std::size_t known = 0;   // known values among them
    double min = 0.0, max = 0.0, mean = 0.0;
    double q10 = 0.0, q25 = 0.0, q50 = 0.0, q75 = 0.0, q90 = 0.0;  // Hyndman-Fan definition 7
    bool sufficient = false;  // known >= kCalibrationMinKnown
    double low = 0.0, high = 1.0;  // band (meaningful only when sufficient)
    double confidence = 0.0;       // (known / total) x min(1, known / 30) x mean metric confidence
    std::size_t heldOutKnown = 0;
    std::size_t heldOutInside = 0;
    std::optional<double> heldOutCoverage;  // inside / known; none when insufficient or no held-out value
    std::vector<double> calibrationValues;  // known values, reference order
    std::vector<double> heldOutValues;
};

struct CalibrationProfile {
    std::vector<std::string> styles;     // sorted
    std::vector<std::string> metricIds;  // symbolic metrics, registry order
    std::vector<TargetDistribution> targets;  // style order, then registry order
    std::size_t calibrationPieces = 0;
    std::size_t heldOutPieces = 0;
    std::optional<double> heldOutCoverage;  // pooled over sufficient targets
    std::vector<std::string> notCalibrated;  // audio preview descriptors (render-level)
    std::string note;
};

// Errors: calibration.empty_reference (no reference, or a style without calibration pieces),
// calibration.duplicate_reference (an id occurs twice, including once per split).
Result<CalibrationProfile> calibrateMetrics(const std::vector<CalibrationReference>& refs);
const TargetDistribution* findTarget(const CalibrationProfile& p, const std::string& style, const std::string& metricId);

// Hyndman-Fan definition 7 on ascending values (linear interpolation at (n - 1) p); requires a non-empty input.
double quantile7(const std::vector<double>& sorted, double p);

// 1 inside [low, high]; otherwise max(0, 1 - d / max(0.1, high - low)), d = distance to the nearest edge.
// nullopt for unknown values and insufficient targets. A distance to the reference band, never a quality score.
std::optional<double> calibratedFitValue(double normalized, const TargetDistribution& t);
std::optional<double> calibratedFit(const MetricValue& v, const TargetDistribution& t);
// Calibrated band when the style has a sufficient target, else the MG-261 advisory interpretation.
TargetFit interpretCalibrated(const MetricValue& v, const CalibrationProfile& p, const std::string& style);

// Sensitivity sweeps on copies: step k = 0..steps (1..12). Transpose +k semitones (pitched tracks, clamped 0..127);
// Tempo x (1 + 0.1 k); Velocity x (1 - 0.06 k) clamped 1..127; Thin removes notes with per-track index i % 8 < k.
enum class Perturbation { Transpose, Tempo, Velocity, Thin };
std::string perturbationName(Perturbation k);  // "transpose", "tempo", "velocity", "thin"
struct SweepRow {
    std::string metricId;
    std::vector<std::optional<double>> values;  // normalized value per step; nullopt = unknown
    double maxAbsChange = 0.0;                  // max |value_k - value_0| over known steps
    std::string classification;                 // "invariant" (< 1e-9), "sensitive" or "unknown" (step 0 unknown)
};
struct SensitivitySweep {
    Perturbation perturbation = Perturbation::Transpose;
    int steps = 0;
    std::vector<SweepRow> rows;  // symbolic metrics, registry order
};
// Errors: calibration.bad_options (steps outside 1..12).
Result<SensitivitySweep> sensitivitySweep(const Composition& c, Perturbation kind, int steps);

// Symbolic registered metrics (all families except audio), registry order, unchanged registry computations.
std::vector<MetricValue> computeSymbolicMetrics(const Composition& c);

// MG-627 rule (MG-1888 moved here): a sufficient band no wider than twice the calibration margin is degenerate.
bool degenerateBand(const TargetDistribution& t);
// The fit a reader shows for one metric in one style: the calibrated band when the style has a sufficient,
// non-degenerate target; the advisory interpretation when the band is degenerate or missing.
struct StyleFit {
    TargetFit fit = TargetFit::Unknown;
    bool calibrated = false;   // fit read from the calibrated band
    bool degenerate = false;   // the style has a degenerate band for the metric (flagged band_degenerate)
    const TargetDistribution* target = nullptr;  // the style's target, if any
};
StyleFit styleFit(const MetricValue& v, const CalibrationProfile& p, const std::string& style);

std::string calibrationReportJson(const CalibrationProfile& p);

}  // namespace mg::analysis
