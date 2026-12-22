// MG-3841 (MG-2603 part 2, AC-4): calibration examples for the derived and neutral analysis weight profiles. The
// expected composites are worked out by hand from the documented weights (docs/guides/engines.md, "Analysis profiles"),
// not computed by the code under test. A planted one-weight change must break the neutral example, and every preset
// profile's weights must add up to 1.
//   profile_calibration_examples_check
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

const analysis::WeightProfile* profileNamed(const std::string& name) {
    for (const auto& p : analysis::presetWeightProfiles())
        if (p.name == name) return &p;
    return nullptr;
}

analysis::MetricResult metric(const std::string& id, double v) {
    analysis::MetricResult m{};
    m.id = id;
    m.value = v;
    m.confidence = 1.0;
    return m;
}

// Fixed values: the eleven common metrics, then the four lofi_hiphop emphases.
std::vector<analysis::MetricResult> fixture() {
    return {metric("harmony.scale_alignment", 1.0),   metric("harmony.chord_tone_ratio", 0.5),
            metric("harmony.cadence_strength", 0.0),  metric("melody.motif_recurrence", 0.75),
            metric("melody.stepwise_ratio", 0.25),    metric("rhythm.meter_coherence", 1.0),
            metric("arrangement.role_separation", 0.5), metric("longform.energy_arc_fit", 0.5),
            metric("longform.theme_recurrence", 0.0), metric("longform.final_resolution", 1.0),
            metric("expression.velocity_range", 0.5), metric("expression.microtiming", 0.5),
            metric("rhythm.syncopation", 1.0),        metric("harmony.chromaticism", 0.0),
            metric("longform.repetition_balance", 0.5)};
}
}  // namespace

MG_TEST_MAIN(profile_calibration_examples_check) {
    const auto metrics = fixture();

    // Neutral (folk_waltz): the common weights, sum 15.
    //   2*1.0 + 2*0.5 + 1*0.0 + 2*0.75 + 1*0.25 + 1*1.0 + 1*0.5 + 2*0.5 + 1*0.0 + 1*1.0 + 1*0.5 = 8.75; 8.75 / 15 = 7/12.
    const double neutralExpected = 7.0 / 12.0;
    const auto* neutral = profileNamed("folk_waltz");
    check(neutral != nullptr, "folk_waltz profile exists");
    if (neutral) {
        check(neutral->basis == "neutral", "folk_waltz basis is neutral, got " + neutral->basis);
        const double got = analysis::compositeScore(metrics, *neutral).score;
        check(std::fabs(got - neutralExpected) < 1e-9, "neutral example: expected 7/12, got " + std::to_string(got));
        // Planted: double one weight; the hand-worked value must no longer match.
        auto planted = *neutral;
        planted.weights["harmony.cadence_strength"] *= 2.0;
        const double plantedGot = analysis::compositeScore(metrics, planted).score;
        check(std::fabs(plantedGot - neutralExpected) > 1e-6, "planted weight change is caught by the neutral example");
    }

    // Derived (boom_bap from lofi_hiphop): common weights plus microtiming 2, syncopation 1, chromaticism 1,
    // repetition_balance 1, sum 20.  8.75 + 2*0.5 + 1*1.0 + 1*0.0 + 1*0.5 = 11.25; 11.25 / 20 = 9/16.
    const double derivedExpected = 9.0 / 16.0;
    const auto* derived = profileNamed("boom_bap");
    const auto* base = profileNamed("lofi_hiphop");
    check(derived != nullptr && base != nullptr, "boom_bap and lofi_hiphop profiles exist");
    if (derived && base) {
        check(derived->basis == "derived:lofi_hiphop", "boom_bap basis is derived:lofi_hiphop, got " + derived->basis);
        const double got = analysis::compositeScore(metrics, *derived).score;
        check(std::fabs(got - derivedExpected) < 1e-9, "derived example: expected 9/16, got " + std::to_string(got));
        check(got == analysis::compositeScore(metrics, *base).score, "boom_bap scores exactly as lofi_hiphop");
    }

    // SC-002: every preset profile's unrounded weights add up to 1.
    for (const auto& p : analysis::presetWeightProfiles()) {
        double sum = 0;
        for (const auto& [id, w] : p.weights) sum += w;
        check(std::fabs(sum - 1.0) < 1e-3, "weights of " + p.name + " sum to 1, got " + std::to_string(sum));
    }

    if (failures) {
        std::printf("profile_calibration_examples_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("profile_calibration_examples_check: OK\n");
    return 0;
}
