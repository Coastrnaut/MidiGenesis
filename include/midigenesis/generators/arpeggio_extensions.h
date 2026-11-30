#pragma once
// MG-236 arpeggio extensions: six arpeggiation strategies whose note order and durations follow exact rules
// (pendulum with alternately skipped endpoints, alternating inversion, rhythmic masking, register exchange,
// interleaved chord sets, phase-shifted arpeggiation) over a two-octave chord ladder starting at the register's low
// edge. Pure C++20, deterministic; no Qt. Context chords are only read.
//
// Provenance: general arpeggiation concepts; the phase-shift rotation is a generic beat-class idea (Cohn 1992, S058,
// cited for the concept only); no pattern from any piece is reproduced.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::arpx {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 24;  // high - low: the ladder [low, low + 23] must fit

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> arpeggioExtension(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-236 strategies (ax_*). Called at the end of registerBuiltinStrategies.
void registerArpeggioExtensionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::arpx
