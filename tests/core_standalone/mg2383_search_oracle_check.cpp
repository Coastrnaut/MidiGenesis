// MG-2383 (extends MG-222): bounded oracle coverage of the constrained melody search and distinct Markov sets.
//   ac01 backlog.r8_110.ac01
//     A: the bounded space holds 2,064 problems, at least 10% feasible and 10% infeasible; the exact feasibility check
//        equals the exhaustive oracle on every problem; the six MG-222 solvers return an oracle-accepted line exactly when
//        the problem is feasible and a typed failure with no line otherwise; the whole run takes under 10 s.
//     B: the distinctness report names a corpus sequence shared (transposed) with the expectation set, a walk copying a
//        corpus window and a walk equal to an expectation sequence; empty sets and a disjoint set are clean; window 1 is
//        refused; walks sampled with a fixed seed give the same report twice.
// Synthetic fixtures only; Qt-free, offline; seeded RandomStream only.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/melody_search.h"

using namespace mg;
using namespace mg::gen;
namespace s = mg::gen::search;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                         \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)

using Solver = std::function<Result<std::vector<int>>(const s::MelodyProblem&, RandomStream&)>;

std::vector<std::pair<std::string, Solver>> solvers() {
    s::ForwardCheckOptions fc;
    fc.leapThreshold = 128;  // history rules never bind on this space
    fc.maxRepeats = 8;
    return {
        {"min_cost", [](const s::MelodyProblem& p, RandomStream& r) { return s::solveMinCost(p, r, 0.0); }},
        {"forward_checking", [fc](const s::MelodyProblem& p, RandomStream& r) { return s::solveForwardChecking(p, fc, r); }},
        {"bidirectional", [](const s::MelodyProblem& p, RandomStream& r) { return s::solveBidirectional(p, r); }},
        {"beam", [](const s::MelodyProblem& p, RandomStream& r) { return s::solveBeam(p, s::kMaxBeamWidth, r); }},
        {"uniform", [](const s::MelodyProblem& p, RandomStream& r) { return s::sampleUniform(p, r); }},
        {"interval_budget",
         [](const s::MelodyProblem& p, RandomStream& r) { return s::solveIntervalBudget(p, std::vector<std::size_t>{0}, 0, s::kMaxBudget, r); }},
    };
}

void partA() {
    const auto t0 = std::chrono::steady_clock::now();
    const auto space = s::boundedOracleSpace();
    EXPECT(space.size() == 2064, "space size 2064");
    std::size_t feasibleCount = 0, mismatches = 0, solverFaults = 0;
    const auto list = solvers();
    for (std::size_t i = 0; i < space.size(); ++i) {
        const auto& p = space[i];
        const auto oracle = s::oracleSolve(p);
        const bool want = oracle.has_value();
        if (want) {
            ++feasibleCount;
            if (!s::oracleSatisfies(p, *oracle)) ++mismatches;
        }
        if (s::feasible(p) != want) {
            ++mismatches;
            if (mismatches <= 3) std::fprintf(stderr, "feasible() disagrees with the oracle on problem %zu\n", i);
        }
        for (const auto& [name, solve] : list) {
            RandomStream rng(1);
            const auto line = solve(p, rng);
            const bool good = want ? (line.ok() && s::oracleSatisfies(p, line.value())) : (!line.ok() && !line.error().code.empty());
            if (!good) {
                ++solverFaults;
                if (solverFaults <= 5)
                    std::fprintf(stderr, "solver %s on problem %zu: %s\n", name.c_str(), i,
                                 line.ok() ? "returned a line" : (line.error().code + ": " + line.error().message).c_str());
            }
        }
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("space %zu problems, %zu feasible, %zu infeasible; mismatches %zu, solver faults %zu; %.2f s\n", space.size(), feasibleCount,
                space.size() - feasibleCount, mismatches, solverFaults, secs);
    EXPECT(feasibleCount * 10 >= space.size(), "at least 10% feasible");
    EXPECT((space.size() - feasibleCount) * 10 >= space.size(), "at least 10% infeasible");
    EXPECT(mismatches == 0, "exact feasibility check equals the oracle on the whole space");
    EXPECT(solverFaults == 0, "every solver answers every problem as the oracle does");
    EXPECT(secs < 10.0, "whole-space run under 10 s");
}

TrainingSequence orig(std::vector<int> p) { return TrainingSequence{std::move(p), "original"}; }

void partB() {
    // Planted overlaps.
    const std::vector<TrainingSequence> corpus = {orig({60, 62, 64, 65, 67, 69, 71, 72, 71, 69}), orig({67, 65, 64, 62, 60})};
    const std::vector<std::vector<int>> expectation = {{57, 59, 60, 62}, {62, 60, 59, 57, 55}, {50, 52, 54}};  // [1] = corpus[1] down 5
    const std::vector<std::vector<int>> walks = {
        {33, 40, 42, 44, 45, 47, 49, 51, 52},       // a leap, then corpus[0]'s first 8 pitches down 20
        {50, 52, 54},                               // equals expectation[2]
        {70, 70, 70},                               // nothing
    };
    auto r = markovSetDistinctness(corpus, walks, expectation, 8);
    EXPECT(r.ok(), "report runs");
    if (r.ok()) {
        const auto& v = r.value();
        EXPECT(!v.clean(), "planted overlaps make the report not clean");
        EXPECT(v.shared.size() == 1 && v.shared[0].corpus == 1 && v.shared[0].expectation == 1, "shared corpus 1 / expectation 1");
        EXPECT(v.walkHeld.size() == 1 && v.walkHeld[0].walk == 1 && v.walkHeld[0].expectation == 2, "walk 1 equals expectation 2");
        bool copy = false;
        for (const auto& c : v.copies) copy = copy || (c.walk == 0 && c.corpus == 0);
        EXPECT(v.copies.size() == 1 && copy, "walk 0 copies a window of corpus 0");
    }
    // Empty and short sets.
    auto e = markovSetDistinctness({}, {}, {}, 8);
    EXPECT(e.ok() && e.value().clean(), "empty sets are clean");
    auto shortOnes = markovSetDistinctness({orig({60})}, {{60}}, {{61}}, 2);
    EXPECT(shortOnes.ok() && shortOnes.value().clean(), "single-pitch sequences are never matched");
    auto bad = markovSetDistinctness(corpus, walks, expectation, 1);
    EXPECT(!bad.ok() && bad.error().code == "markov.bad_window", "window 1 refused");
    // Sampled walks against a disjoint expectation set: clean and reproducible.
    const std::vector<TrainingSequence> train = {orig({60, 62, 64, 62, 60, 59, 60, 64, 67, 65, 64, 62}), orig({67, 69, 67, 65, 64, 65, 67, 72})};
    auto model = trainMarkov(train, 1);
    EXPECT(model.ok(), "train");
    if (model.ok()) {
        auto sample = [&] {
            RandomStream rng(7);
            std::vector<std::vector<int>> w;
            for (int k = 0; k < 4; ++k) w.push_back(sampleMarkov(model.value(), 60 + 2 * k, 6, 55, 79, rng));
            return w;
        };
        const auto w1 = sample(), w2 = sample();
        EXPECT(w1 == w2, "same seed, same walks");
        const std::vector<std::vector<int>> held = {{48, 55, 48, 43}, {72, 79, 84, 79, 72}};  // leaps no training interval has
        auto a = markovSetDistinctness(train, w1, held, 8);
        auto b = markovSetDistinctness(train, w2, held, 8);
        EXPECT(a.ok() && b.ok() && a.value().clean() && b.value().clean(), "disjoint expectation set and short walks give a clean report");
    }
}

void ac01() {
    partA();
    partB();
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2383_search_oracle_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2383_search_oracle_check <ac01>\n");
        return 2;
    }
    const std::string ac = argv[1];
    if (ac == "ac01") ac01();
    else {
        std::fprintf(stderr, "unknown case %s\n", ac.c_str());
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mg2383_search_oracle_check %s: OK\n", ac.c_str());
    return 0;
}
