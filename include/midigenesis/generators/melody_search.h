#pragma once
// MG-222 constrained melody search: a small melodic constraint-satisfaction model, a feasibility oracle and
// bounded solvers (dynamic programming, forward checking, bidirectional completion, reachability-aware beam,
// uniform path sampling, interval-budget DP). Pure C++20, deterministic given a RandomStream; no Qt.
//
// Provenance: textbook concepts only (CSP formulation and forward checking, Haralick & Elliott 1980; dynamic
// programming, Bellman 1957; bidirectional search, Pohl 1971; Fux-style melodic rules). Original implementation.
#include <cstddef>
#include <optional>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::search {

inline constexpr int kStepLimit = 2;                  // semitones: a "step" for stepIn/stepOut and gap-fill
inline constexpr int kMaxBeamWidth = 64;
inline constexpr int kMaxBudget = 256;                // semitones of motion per phrase
inline constexpr std::size_t kMaxNodes = 200000;      // forward-checking node budget ceiling

struct SearchSlot {
    Tick start = 0;
    Tick duration = 0;            // > 0
    std::vector<int> allowed;     // candidate MIDI pitches (unary constraints already applied)
    bool stepIn = false;          // interval into this slot must be <= kStepLimit
    bool stepOut = false;         // interval out of this slot must be <= kStepLimit
    int velocity = 85;            // 1..127
};

struct MelodyProblem {
    std::vector<SearchSlot> cells;  // ordered, non-overlapping
    int maxLeap = 7;                // >= 0 semitones between neighbours
    bool allowRepeats = true;       // false: neighbours must differ
};

// History-dependent rules enforced by forward checking (not expressible as neighbour constraints).
struct ForwardCheckOptions {
    int leapThreshold = 5;                    // |interval| >= threshold must be followed by a contrary step (gap fill)
    int maxRepeats = 2;                       // at most this many consecutive equal intervals of 0 (i.e. maxRepeats+1 equal pitches forbidden)
    std::vector<std::size_t> phraseStarts;    // slot indices starting phrases (used by requireLeapPerPhrase)
    bool requireLeapPerPhrase = false;        // every phrase of >= 4 cells contains a leap >= leapThreshold
    std::size_t nodeBudget = kMaxNodes;       // assignments tried before search.budget_exhausted (clamped to kMaxNodes)
};

struct PhraseBand { std::size_t start = 0; int lo = 0; int hi = 0; };  // total |motion| inside the phrase in [lo, hi]

// search.invalid: no cells, a non-positive duration or a negative leap limit.
Status validate(const MelodyProblem& p);
// True if pitch a at slot i may be followed by pitch b at slot i + 1.
bool transitionOk(const MelodyProblem& p, std::size_t i, int a, int b);
bool satisfies(const MelodyProblem& p, const std::vector<int>& pitches);
bool feasible(const MelodyProblem& p);
long double countSolutions(const MelodyProblem& p);

// Exact minimum of sum |interval| (+ seeded per-node noise in [0, noise)) over all satisfying lines.
// MG-2121 tie-break (contract specs/2121-mg-2121-generation-engines-system-create/contracts/tie-break.md): among lines
// of exactly equal cost the lowest line compared cell by cell is returned (pitch values decide, never the order of a
// cell's allowed list). With noise 0 nothing is drawn from rng, so every seed gives the same line.
Result<std::vector<int>> solveMinCost(const MelodyProblem& p, RandomStream& rng, double noise = 0.0);
Result<std::vector<int>> solveForwardChecking(const MelodyProblem& p, const ForwardCheckOptions& o, RandomStream& rng);
bool satisfiesHistory(const MelodyProblem& p, const ForwardCheckOptions& o, const std::vector<int>& pitches);
Result<std::vector<int>> solveBidirectional(const MelodyProblem& p, RandomStream& rng);
Result<std::vector<int>> solveBeam(const MelodyProblem& p, int beamWidth, RandomStream& rng);
Result<std::vector<int>> sampleUniform(const MelodyProblem& p, RandomStream& rng);
Result<std::vector<int>> solveIntervalBudget(const MelodyProblem& p, const std::vector<PhraseBand>& bands, RandomStream& rng);
Result<std::vector<int>> solveIntervalBudget(const MelodyProblem& p, const std::vector<std::size_t>& phraseStarts, int lo, int hi, RandomStream& rng);

std::vector<Note> realize(const MelodyProblem& p, const std::vector<int>& pitches);

// MG-1537: a melody that keeps fixed anchor notes
// (contract: specs/1537-mg-1537-generation-engines-musician-create-part-1-of-2-part-3/contracts/anchored-melody.md).
struct MelodyAnchor {
    Tick start = 0;
    Tick duration = 0;  // > 0
    int pitch = 60;     // inside [in.low, in.high]
    int velocity = 96;  // 1..127
};
// The beat grid of `in` (strong beats on chord tones, other beats on scale pitches, all inside [low, high]) with every
// anchor as a one-pitch cell at its exact span; grid cells are cut around anchors. Solved exactly (solveMinCost with
// `noise`, default 0.5; MG-2121: 0 = the exact route, equal-cost joins settled by the tie-break above); if no line exists, solved once more with scale pitches on strong beats too. Every anchor is a note of the
// result with its start, duration, pitch and velocity; neighbouring notes differ by at most maxLeap semitones.
// Errors: melody.anchor_invalid, melody.anchor_out_of_range, melody.anchor_overlap, melody.anchor_infeasible.
Result<std::vector<Note>> anchoredMelody(const StrategyInput& in, const std::vector<MelodyAnchor>& anchors, int maxLeap, RandomStream& rng,
                                         double noise = 0.5);

// MG-2383 (contract specs/2383-mg-2383-extends-mg-222-constrained-melody-search/contracts/oracle-and-distinctness.md):
// a fixed bounded space of 2,064 small problems (1-3 one-beat cells; allowed sets {60} {63} {60,62} {61,65} {60,64,66}
// or empty; leap limit 0, 1, 2 or 4; repeats allowed or not) and an exhaustive oracle that shares no code with the
// solvers above: every assignment is tried in odometer order and checked against the neighbour rules itself.
std::vector<MelodyProblem> boundedOracleSpace();
bool oracleSatisfies(const MelodyProblem& p, const std::vector<int>& pitches);
std::optional<std::vector<int>> oracleSolve(const MelodyProblem& p);  // first satisfying line, nullopt when none

// Appends the seven MG-222 catalog strategies (search_*). Called at the end of registerBuiltinStrategies.
void registerConstrainedSearchStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::search
