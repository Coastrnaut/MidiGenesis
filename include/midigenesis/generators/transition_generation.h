#pragma once
// MG-249 transition generation: seven seeded, bounded strategies that respect an exact transition window - the last
// `window_bars` bars before the boundary (span end). Every note lies entirely in the body (before the window start
// ws) or in the window; the body follows its rule, the window the strategy's rule, and the last note ends exactly at
// the boundary. General transition devices; original implementation; no copied fills or patterns. Pure C++20, no Qt.
// See specs/249-mg-249-transition-generation.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::tr {

inline constexpr int kMinSpan = 12;        // high - low (melodic strategies)
inline constexpr int kMaxSteps = 8192;     // half-beat steps per run
inline constexpr int kMaxWindowBars = 4;
inline constexpr int kToms[6] = {50, 48, 47, 45, 43, 41};  // GM toms, high to low

// Start of the transition window from `window_bars` (default 1 when absent). Error transition.infeasible when the
// value is not an integer in [1, 4] or leaves no body bar.
Result<Tick> windowStart(const StrategyInput& in);
// Pitch classes of the chord sounding at the boundary, else the key's tonic triad (root first).
std::vector<int> arrivalChord(const StrategyInput& in);
// Diatonic triads (scale degrees d, d + 2, d + 4) sharing a pitch class with the chord at ws - 1 and the arrival chord.
std::vector<std::vector<int>> pivotTriads(const StrategyInput& in, Tick ws);

// The notes strategy `id` renders from the stream the registered strategy receives (sorted by start, then pitch).
// Errors: transition.infeasible, transition.budget, transition.unknown_strategy.
Result<std::vector<Note>> transitionStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the seven MG-249 strategies (tr_*). Called at the end of registerBuiltinStrategies.
void registerTransitionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::tr
