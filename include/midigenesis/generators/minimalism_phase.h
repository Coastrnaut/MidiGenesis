#pragma once
// MG-243 minimalism and phase: five seeded, bounded process transformations on original cells (generic process
// techniques; no named work is imitated): an additive process, a subtractive process, a gradual phase shift whose
// offset cycle is bounded (2N bars), a rhythmic permutation stepping through lexicographic successors, and a register
// accumulation of parallel layers. Pure C++20, no Qt. See specs/243-mg-243-minimalism-and-phase.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::mph {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;      // high - low
inline constexpr int kMinSlots = 3;      // half beats per bar
inline constexpr int kMaxSteps = 8192;   // half-beat steps per run
inline constexpr int kAdditiveRepeats = 2;

inline constexpr int kDefaultPhaseStepBars = 2;  // MG-1498: mp_phase_shift step_bars default (the original rule)
inline constexpr int kMaxPhaseStepBars = 16;

// Phase offset of the upper voice in bar b for an N-slot cell and a step of L bars: floor(b / L) mod N; the last bar of
// each step group drifts, the others are locked (L = 2: locked even bars, drift odd bars).
int phaseOffset(int bar, int n, int step = kDefaultPhaseStepBars);
// Bars after which the phase process returns to offset 0 in a locked bar: L x N.
int phaseCycleBars(int n, int step = kDefaultPhaseStepBars);
// The step_bars parameter of a run (kDefaultPhaseStepBars when absent, as in direct calls).
int phaseStepBars(const StrategyInput& in);
// Lexicographic successor of v; the last permutation wraps to the sorted first one.
std::vector<int> nextPermutation(std::vector<int> v);
// Number of distinct permutations of a multiset (the permutation cycle length).
long long permutationCycleLength(const std::vector<int>& multiset);
// Seeded durations (half beats, each 1-3) summing to n, containing at least one 1 and one 2, sorted ascending.
std::vector<int> durationParts(int n, RandomStream& rng);
// Extra layers of the register accumulation for P scale positions: min(3, floor((P - 1) / 2) - 1).
int accumulationLayers(int scalePositions);

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> minimalismPhaseStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-243 strategies (mp_*). Called at the end of registerBuiltinStrategies.
void registerMinimalismPhaseStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::mph
