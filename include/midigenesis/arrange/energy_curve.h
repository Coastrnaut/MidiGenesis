#pragma once
// MG-441 energy curve: intended energy (the sections' stored plan targets) against measured energy (the existing MG-276
// per-bar measurement, relative to the busiest bar), with target-only edits and explicit generation requests. Qt-free,
// part of mg_core (module `arrange`). Contract: specs/441-mg-441-energy-curve/contracts/energy-curve.md.
//
// setEnergyTarget changes exactly one Section::energy (the studio applies it through StudioDocument::apply as one
// undo step, MG-327 seam). Nothing here generates music: requestEnergyGeneration only describes a request (section,
// bars, target) for the caller to hand to the generation features after an explicit user action.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

struct EnergyPoint {
    int bar = 0;
    std::optional<double> target;    // covering section's target; nullopt = no plan target
    std::optional<double> measured;  // MG-276 energy; nullopt = no material in the bar
    int section = -1;                // covering section index (first in song order), -1 none
    bool overlap = false;            // more than one section covers the bar
};

struct SectionEnergy {
    std::size_t index = 0;
    std::string label;
    int startBar = 0;
    int bars = 0;
    double target = 0.0;
    std::optional<double> measuredMean;  // over the section's bars with material
    std::optional<double> difference;    // measuredMean - target
    int barsWithMaterial = 0;            // MG-1438: the mean's denominator (bars of the section with material)
    bool locked = false;
    std::string description;  // "chorus: target 0.80, measured 0.55, 0.25 below target"
};

struct EnergyCurve {
    std::string fingerprint;
    std::vector<EnergyPoint> points;
    std::vector<SectionEnergy> sections;
    std::string note;          // the measurement caveat shown with the curve
    double scaleRaw = 0.0;         // MG-1438: raw energy of the busiest bar (the scale denominator); 0 when no material
    std::optional<int> scaleBar;   // MG-1438: that bar (0-based); unset when the song has no material
    std::string text() const;  // readable list (sections, then bars)
};

// Errors pass through from analysis::buildEvaluationView.
Result<EnergyCurve> buildEnergyCurve(const Composition& song);

inline constexpr const char* kEnergyMeasurementNote =
    "Measured energy is an estimate of activity and loudness (onsets per quarter x mean velocity), relative to the "
    "busiest bar of the song; it is not a quality judgement.";

// MG-1438: one section of the curve with its values and both denominators (the bars the mean is taken over and the
// busiest-bar scale). Read-only. Contract: specs/1438-mg-1438-auto-refine-loop-musician-measure/contracts/section-inspection.md.
struct SectionInspectionRow {
    int bar = 0;                     // 0-based
    std::optional<double> measured;  // nullopt = no material
    bool overlap = false;
};
struct SectionInspection {
    std::size_t index = 0;
    std::string label;
    int startBar = 0;
    int bars = 0;
    double target = 0.0;
    std::optional<double> measuredMean;
    int barsWithMaterial = 0;
    std::vector<SectionInspectionRow> rows;
    std::optional<int> scaleBar;
    double scaleRaw = 0.0;
    std::string text() const;
};
// Errors: energy.bad_section.
Result<SectionInspection> inspectEnergySection(const EnergyCurve& curve, std::size_t section);

// Changes only song.sections[section].energy (rounded to two decimals). Errors: energy.bad_section, energy.locked,
// energy.bad_value (not finite or outside 0..1), energy.no_change. The song is unchanged on error.
Status setEnergyTarget(Composition& song, std::size_t section, double value);

struct EnergyGenerationRequest {
    std::size_t section = 0;
    std::string label;
    int startBar = 0;
    int endBar = 0;  // half-open
    double target = 0.0;
    std::string fingerprint;  // song version the request was made from
};
// Describes a generation request for one section; never changes the song. Errors: energy.bad_section, energy.locked.
Result<EnergyGenerationRequest> requestEnergyGeneration(const Composition& song, std::size_t section);

}  // namespace mg::arrange
