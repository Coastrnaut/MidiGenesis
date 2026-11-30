#pragma once
// MG-232 groove algorithms: six bounded feel transformations (accent redistribution, correlated timing deviations,
// laid-back bass, push-pull ensemble, swing ratio curve, ghost-note variation) applied to a deterministic two-layer
// reference pattern. Amount 0 is the identity; no input note moves by more than floor(amount x pulse / 3) ticks.
// Pure C++20, deterministic; no Qt.
//
// Provenance: groove and microtiming concepts (Witek et al. 2014, S020; Janata et al. 2012, S025; pulse grid after
// Toussaint 2005, S021) and general performance practice (swing, laid-back feel, ghost notes). All parameters are
// original; no named groove template, quantise preset or recording is used; no perceptual claim is made.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::groovealg {

inline constexpr int kMinRegister = 24;            // semitones: two register halves
inline constexpr int kMinBars = 2;
inline constexpr double kAutocorrelation = 0.9;    // AR(1) coefficient of correlated timing
inline constexpr int kGhostMaxVelocity = 40;

// Reference pattern from the context alone: layer 0 (below the register middle) the chord root on every beat,
// layer 1 (upper half) chord tones on every half-beat pulse.
std::vector<Note> grooveReference(const StrategyInput& in);

// floor(amount x pulse / 3) ticks, pulse = half a beat.
Tick timingBound(const StrategyInput& in, double amount);

// Applies approach `id` to `notes`: input notes are returned in input order (pitch and duration kept, onset moved by
// at most timingBound, clamped into the span), followed by any added ghost notes.
Result<std::vector<Note>> applyGrooveAlgorithm(const std::string& id, const std::vector<Note>& notes, const StrategyInput& in,
                                               double amount, RandomStream& rng);

// Appends the six MG-232 strategies (gv_*). Called at the end of registerBuiltinStrategies.
void registerGrooveAlgorithmStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::groovealg
