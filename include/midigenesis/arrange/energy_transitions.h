#pragma once
// MG-2503 (extends MG-441, part 1 of 2): read-only section transition report over the MG-441 energy curve. Contract:
// specs/2503-mg-2503-extends-mg-441-energy-curve-part-1-of-2/contracts/energy-transitions.md.
//   - boundaries: planned direction of the target change against the measured change across the boundary bars, with a
//     contradiction mark when they oppose (AC-1, AC-7);
//   - shapes: each section's bar profile (steady, build, fade, spike, dip, uneven, unknown) and an "average hides" mark
//     when the mean matches the target but the bars move (AC-1, AC-5);
//   - arrivals: whether each section's first melody note is a chord tone (AC-6);
//   - the proxy statement: relative note activity is not actual loudness (AC-4).
// The MG-441 curve, its note, target edits and generation requests are unchanged; no metric registry row. Thresholds
// are reporting conventions, not calibrated quality thresholds. Qt-free, offline, deterministic.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::arrange {

inline constexpr double kEnergyDirectionStep = 0.05;   // rise above +0.05, drop below -0.05, else hold
inline constexpr double kEnergySteadyRange = 0.10;     // steady: max - min below this
inline constexpr double kEnergyOutlierStep = 0.25;     // spike / dip: one bar this far from the mean of the others
inline constexpr double kEnergyAverageMatch = 0.10;    // "average hides": |mean - target| <= this

inline constexpr const char* kEnergyProxyNote =
    "Relative note activity is a proxy for energy, not actual loudness: it counts onsets and velocities relative to the "
    "busiest bar and does not hear dynamics, mixing, timbre or tempo.";
inline constexpr const char* kEnergyMeasurementKind = "relative note activity";

struct SectionShape {
    std::size_t section = 0;  // index in song.sections
    std::string label;
    int startBar = 0, bars = 0;
    double target = 0.0;
    std::vector<double> measured;        // bars with material, in bar order
    std::optional<double> measuredMean;  // the MG-441 section mean
    std::string shape = "unknown";       // steady | build | fade | spike | dip | uneven | unknown
    bool averageHides = false;
    std::string note;  // the sentence shown when averageHides
};

struct EnergyBoundary {
    std::size_t from = 0, to = 0;  // section indexes
    std::string fromLabel, toLabel;
    int bar = 0;                    // the later section's first bar (0-based)
    double plannedChange = 0.0;     // later target - earlier target
    std::string planned;            // rise | drop | hold
    std::optional<double> measuredChange;  // first bar of later - last bar of earlier
    std::string measured = "unknown";      // rise | drop | hold | unknown
    bool matches = false;
    bool contradiction = false;  // planned rise measured drop, or planned drop measured rise
};

struct SectionArrival {
    std::size_t section = 0;
    std::string label;
    std::string outcome = "no_melody_note";  // chord_tone | non_chord_tone | no_chord | no_melody_note
    int bar = 0;                             // the section's first bar (0-based)
    std::optional<int> pitch;
    std::string chord;  // symbol of the sounding chord, empty when none
};

struct EnergyTransitionReport {
    std::vector<SectionShape> shapes;
    std::vector<EnergyBoundary> boundaries;
    std::vector<SectionArrival> arrivals;
    std::string measurementKind;
    std::string proxyNote;
    std::vector<const EnergyBoundary*> contradictions() const;
    std::string text() const;
};

// Sections in start-bar order (song order on ties), zero-bar sections skipped. Errors pass through from buildEnergyCurve.
Result<EnergyTransitionReport> buildEnergyTransitions(const Composition& song);

}  // namespace mg::arrange
