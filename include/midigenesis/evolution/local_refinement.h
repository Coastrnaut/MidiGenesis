#pragma once
// MG-280 local refinement of one region of a composition with the MG-277 mutation catalog as the move set:
//   - stochastic first-improvement hill climbing (accept a proposal only when the score rises);
//   - bounded beam refinement (keep the best `beamWidth` distinct states, expand each `beamExpansions` times);
//   - simulated annealing (after Kirkpatrick, Gelatt & Vecchi 1983; Metropolis acceptance exp(delta / T),
//     geometric cooling T_k = T0 * cooling^k); T0 = 0 reproduces hill climbing exactly;
//   - Pareto acceptance (a proposal is accepted when no archived state dominates it; the archive keeps the
//     mutually non-dominated states).
// Every proposal is an applyMutation inside the configured region, so material outside the region and all
// locked material are unchanged by construction (and audited); an optional hard constraint must hold for every
// accepted state. Deterministic per seed; bounded by a proposal budget, optional time budget and cancellation.
// Pure C++20, no Qt, no network.
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/mutation_catalog.h"

namespace mg::evo {

enum class RefinementMethod { HillClimb, Beam, Annealing, Pareto };
std::string refinementMethodName(RefinementMethod m);
Result<RefinementMethod> refinementMethodFromName(const std::string& name);

using ObjectivesFn = std::function<std::vector<double>(const Composition&)>;  // every objective is maximized
using ConstraintFn = std::function<bool(const Composition&)>;                 // hard constraint on accepted states

// a dominates b: same size, a >= b everywhere and a > b somewhere.
bool dominates(const std::vector<double>& a, const std::vector<double>& b);

inline constexpr std::size_t kMaxParetoArchive = 64;

struct RefinementConfig {
    RefinementMethod method = RefinementMethod::HillClimb;
    MutationTarget region;                 // proposals act only here
    std::vector<std::string> ops;          // empty = every MG-277 catalog operator
    int iterations = 200;                  // proposal budget (1..1'000'000)
    int beamWidth = 4;                     // beam: states kept (1..256)
    int beamExpansions = 4;                // beam: proposals per state and round (1..256)
    double initialTemperature = 0.05;      // annealing: T0 >= 0
    double cooling = 0.98;                 // annealing: 0 < cooling <= 1
    std::uint64_t seed = 1;
    double timeBudgetSeconds = 0;          // 0 = unlimited (results then depend only on the seed)
};

struct RefinementStep {
    int proposal = 0;
    std::string op;
    bool applied = false;                  // false: the operator refused (typed mutation error)
    bool accepted = false;
    double score = 0.0;                    // scalar methods
    std::vector<double> objectives;        // Pareto
    std::string note;                      // mutation description, error code or acceptance reason
};

struct RefinementResult {
    std::string method;
    Composition best;
    double initialScore = 0.0, bestScore = 0.0;
    std::vector<double> initialObjectives, bestObjectives;
    std::vector<Composition> front;                   // Pareto archive (mutually non-dominated)
    std::vector<std::vector<double>> frontObjectives;
    int proposals = 0, accepted = 0, rejectedByOperator = 0, rejectedByConstraint = 0;
    std::size_t maxBeamSize = 0;
    std::string stopReason;                           // "iterations", "budget", "cancelled"
    std::vector<double> bestTrajectory;               // best scalar score (Pareto: first objective) after each proposal
    std::vector<RefinementStep> log;
};

// Errors: refine.bad_config, refine.constraint_violated (start state), refine.invalid_result (defensive audit),
// mutation.unknown_op, mutation.bad_target.
Result<RefinementResult> refine(const Composition& start, const RefinementConfig& cfg, const ScoreFn& score, const ObjectivesFn& objectives = {},
                                const ConstraintFn& constraint = {}, const std::atomic<bool>* cancel = nullptr);

}  // namespace mg::evo
