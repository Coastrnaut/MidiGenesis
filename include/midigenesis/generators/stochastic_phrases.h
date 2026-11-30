#pragma once
// MG-241 stochastic phrase design: five seeded, bounded strategies built on original, hand-written fixtures (no learned
// or commercial corpus): constrained first-order sampling over an unweighted successor relation with backward
// feasibility (boolean reachability, no transition probabilities are compiled or renormalised), a discrete renewal
// rhythm, a correlated (persistent) random walk, a weighted context-free grammar with a finite language, and
// duration-conditioned sampling (state-dependent durations, explicit-duration semi-Markov style). Pure C++20, no Qt.
// See specs/241-mg-241-stochastic-phrase-design.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::sph {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;     // high - low
inline constexpr int kMaxSteps = 8192;  // half-beat steps per run
inline constexpr int kPersistNum = 3, kPersistDen = 4;  // correlated walk: keep direction with probability 3/4

// Index of a draw from integer weights (rng.below(sum)); weights must be non-negative with a positive sum.
int sampleWeighted(const std::vector<int>& weights, RandomStream& rng);

// Unweighted first-order successor relation over states 0..states-1.
struct SuccessorModel { int states = 0; std::vector<std::vector<int>> next; };
SuccessorModel stepModel(int states);  // successors i-2, i-1, i+1, i+2 inside 0..states-1
// feasible[k][s] is true when s is allowed at step k and some successor path through allowed states ends at step K-1
// in a target state (K = allowed.size()). Computed backward; O(K x edges).
std::vector<std::vector<bool>> backwardFeasible(const SuccessorModel& m, const std::vector<std::vector<bool>>& allowed,
                                                const std::vector<bool>& target);
// Forward sampling from `start`: each step picks uniformly among successors that are feasible at the next step.
// Error stochastic.infeasible when the start state is not feasible.
Result<std::vector<int>> sampleConstrained(const SuccessorModel& m, const std::vector<std::vector<bool>>& allowed,
                                           const std::vector<bool>& target, int start, RandomStream& rng);

// Renewal rhythm: weights of inter-onset intervals 1, 2, 3, 4 half beats (original fixtures).
const std::vector<std::vector<int>>& renewalDistributions();

// Correlated walk on 0..states-1 with steps of +-1: keep direction with probability 3/4, otherwise reverse; at a
// boundary the step is forced inward. Returns steps + 1 positions starting with `start`.
std::vector<int> correlatedWalk(int states, int start, int dir, int steps, RandomStream& rng);

// Weighted grammar (original fixture), terminals u (+1 scale step), d (-1), r (repeat):
//   S -> A B (3) | C (1);  A -> u u (2) | u r (1);  B -> d d (2) | r d (1);  C -> u d d u (1);  R -> u d (1) | r r (1)
std::string sampleGrammar(char symbol, RandomStream& rng);  // symbol 'S' (4 terminals) or 'R' (2 terminals)

// Chord-tone durations in half beats and their weights: 2 (3), 3 (1), 4 (2).
const std::vector<int>& chordToneDurations();
const std::vector<int>& chordToneDurationWeights();

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> stochasticPhraseStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-241 strategies (sp_*). Called at the end of registerBuiltinStrategies.
void registerStochasticPhraseStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::sph
