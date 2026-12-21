#pragma once
// MG-239 reaction-diffusion and automata: five strategies on small bounded integer grids, each with its update rule
// exposed: a Gray-Scott-inspired fixed-point reaction-diffusion ring (Gray and Scott 1984 kinetics; Pearson 1993), the
// Greenberg-Hastings excitable medium (1978), Fredkin's second-order reversible elementary automata (Toffoli and
// Margolus 1990), the cyclic cellular automaton (Bramson and Griffeath 1989; Fisch, Gravner and Griffeath 1991) and
// pulse-coupled integer oscillators (after Mirollo and Strogatz 1990). All state is integer; every loop has a fixed
// iteration count. Pure C++20, no Qt. See specs/239-mg-239-reaction-diffusion-and-automata.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::ra {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;     // high - low
inline constexpr int kMaxSteps = 8192;  // half-beat steps per run
inline constexpr int kGsScale = 4096;   // full scale of the fixed-point concentrations
inline constexpr int kGsUpdatesPerBar = 20;
inline constexpr int kGsThreshold = 512;
inline constexpr int kGsReseedBelow = 256;

// Gray-Scott-inspired ring: u' = clamp(u + fl(lap u / 5) - r + fl(3 (S - u) / 100)),
// v' = clamp(v + fl(lap v / 10) + r - fl(9 v / 100)), r = fl(u v^2 / S^2), S = 4096, fl = floor division.
struct GsState { std::vector<int> u, v; };
GsState grayScottUpdate(const GsState& s);
// v after each bar of 20 updates; seed pair (c0, c0 + 1); after bar b, if max v < 256, reseed (c0 + 3 (b + 1)) and
// the next cell (mod cells).
std::vector<std::vector<int>> grayScottBars(int cells, int c0, int bars);

// Greenberg-Hastings, states 0 resting, 1 excited, 2-4 refractory.
std::vector<int> excitableUpdate(const std::vector<int>& s);
// State at each step k (after exciting the resting pacemaker when k mod period == 0), starting from rest.
std::vector<std::vector<int>> excitableRun(int cells, int pacemaker, int period, int steps);

// Elementary rule on a ring: new bit = bit (4 left + 2 centre + right) of `rule`.
std::vector<int> ecaUpdate(const std::vector<int>& x, int rule);
// Fredkin's second-order construction: f_rule(cur) XOR prev (forward), and by symmetry the backward step.
std::vector<int> reversibleNext(const std::vector<int>& prev, const std::vector<int>& cur, int rule);

// Cyclic automaton: a cell advances to (s + 1) mod n when a ring neighbour holds (s + 1) mod n.
std::vector<int> cyclicUpdate(const std::vector<int>& s, int n);

// Pulse-coupled integer oscillators with period `period`: each step every phase grows by 1; oscillators reaching the
// period fire, reset to 0 and add `coupling` to every oscillator that has not fired in this step (absorption).
// Returns the voices that fired at each step (ascending).
std::vector<std::vector<int>> coupledRun(std::vector<int> phases, int period, int coupling, int steps);

// MG-3788 exact retrograde (offsets from spanStart, span = spanEnd - spanStart): keeps every note with
// 2 s + d <= span, adds for each kept note with 2 s + d < span its mirror at span - s - d (same length, pitch and
// velocity) and drops every other note. Sorted by start, then pitch. Used by ra_reversible_palindrome when its opt-in
// parameter exact_retrograde is 1.
std::vector<Note> exactRetrograde(const std::vector<Note>& notes, Tick spanStart, Tick spanEnd);

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> automataStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-239 strategies (ra_*). Called at the end of registerBuiltinStrategies.
void registerReactionAutomataStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::ra
