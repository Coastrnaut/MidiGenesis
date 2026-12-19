#pragma once
// MG-225 melodic expectation: an explainable expectancy score and five expectancy-driven melody variants.
// Pure C++20, deterministic; no Qt.
//
// Provenance: concepts of melodic implication and realization (Narmour 1990), their simplified readings in the
// literature (e.g. Schellenberg 1997), gap-fill (Meyer 1956) and expectation/surprise (Huron 2006). The four
// components, weights and thresholds below are original choices; no published coefficients, proprietary engine
// or melody is reproduced. Scores are model estimates, not perceptual measurements.
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::expect {

inline constexpr double kSurpriseThreshold = 0.35;
inline constexpr double kRealizationThreshold = 0.6;   // resolution after a surprise
inline constexpr double kRealizationMean = 0.77;       // measured mean the implication-realization variant targets (tested)
inline constexpr int kLargeInterval = 6;  // semitones: a "large" implicative interval

struct ExpectancyBreakdown {
    double proximity = 0;              // 1 - |c - p1| / 12, floored at 0
    double registralDirection = 0;     // continuation after small, reversal after large
    double intervallicDifference = 0;  // similar size after small, smaller after large
    double registralReturn = 0;        // |c - p2| <= 2
    double total = 0;                  // 0.4 P + 0.25 RD + 0.2 ID + 0.15 RR (equals P when there is no p2)
};

// MG-1647: everything the model reads, by name. An explanation of a score names exactly these and reads their values only
// through this structure, so it cannot list a feature the model does not use.
struct ExpectancyInputs {
    int pitchBeforePrevious = -1;  // -1 = absent (the second note of a line)
    int previousPitch = 60;
    int pitch = 60;
};
inline constexpr const char* kExpectancyInputNames[3] = {"pitch_before_previous", "previous_pitch", "pitch"};

// The score of one note from its inputs (the model itself).
ExpectancyBreakdown breakdown(const ExpectancyInputs& in);
// p2 < 0 means "no pitch before p1". Same as breakdown({p2, p1, c}).
ExpectancyBreakdown breakdown(int p2, int p1, int c);
double expectancy(int p2, int p1, int c);
// Element 0 is 1.0 (unscored); element i scores pitch i after pitches i-2 (if any) and i-1.
std::vector<double> lineExpectancy(const std::vector<int>& pitches);

// Appends the five MG-225 strategies (expect_*). Called at the end of registerBuiltinStrategies.
void registerMelodicExpectationStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::expect
