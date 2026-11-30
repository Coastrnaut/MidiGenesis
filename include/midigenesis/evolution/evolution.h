#pragma once
// Batch candidates and evolutionary refinement (MG-087..MG-091).
#include <atomic>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/song.h"

namespace mg::evo {

struct Candidate {
    std::string id;                 // stable: "c<generation>-<index>"
    std::uint64_t seed = 0;
    Composition comp;
    double score = 0.0;
    std::vector<std::string> lineage;  // parent ids and operations
    int generation = 0;
};

// ---------------- MG-087 batch ----------------
struct BatchConfig { int count = 100; std::uint64_t baseSeed = 1; double timeBudgetSeconds = 0; std::size_t maxTotalNotes = 50'000'000; };
struct BatchResult { std::vector<Candidate> candidates; bool cancelled = false; bool budgetExhausted = false; std::vector<std::string> log; };
using ScoreFn = std::function<double(const Composition&)>;
BatchResult generateBatch(const gen::ComposeRequest& base, const BatchConfig& cfg, const ScoreFn& score, const std::atomic<bool>* cancel = nullptr);

// ---------------- MG-088 selection ----------------
struct SelectionConfig { int survivors = 20; int elites = 4; double diversityWeight = 0.3; };
double genomeDistance(const Composition& a, const Composition& b);  // 0..1 symbolic distance
// Elitism first, then greedy by score + diversity bonus (distance to already selected).
std::vector<std::size_t> select(const std::vector<Candidate>& pop, const SelectionConfig& cfg);

// ---------------- MG-089 mutation ----------------
enum class Mutation { Phrase, Rhythm, Chord, Octave, Arrangement, Instrumentation };
std::string mutationName(Mutation m);
struct MutationResult { bool applied = false; std::string description; };
// Applies a mutation to unlocked material only; returns applied=false (candidate unchanged) when only locked material is eligible.
MutationResult mutate(Composition& c, Mutation m, RandomStream& rng);

// ---------------- MG-090 crossover ----------------
struct CrossoverResult { Composition child; std::vector<std::string> log; };
// Section-aligned crossover: takes whole sections (all tracks) from either parent at section boundaries; tracks
// must align by role. Repair re-sorts events, re-assigns IDs and clips notes crossing boundaries.
Result<CrossoverResult> crossover(const Composition& a, const Composition& b, RandomStream& rng);

// ---------------- MG-091 refinement ----------------
struct EvolutionConfig {
    int population = 20, generations = 10;
    SelectionConfig selection{8, 2, 0.3};
    double mutationRate = 0.8, crossoverRate = 0.3;
    int stagnationLimit = 3;     // generations without improvement before stopping
    double timeBudgetSeconds = 0;
    std::uint64_t seed = 1;
};
struct EvolutionReport {
    Candidate best;
    std::vector<double> bestPerGeneration;
    int generationsRun = 0;
    std::string stopReason;      // "generations", "stagnation", "budget", "cancelled"
    bool improved = false;
    std::vector<std::string> lineageLog;
};
EvolutionReport evolve(const gen::ComposeRequest& base, const EvolutionConfig& cfg, const ScoreFn& score, const std::atomic<bool>* cancel = nullptr);

}  // namespace mg::evo
