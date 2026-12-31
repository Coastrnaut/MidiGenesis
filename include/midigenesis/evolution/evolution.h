#pragma once
// Batch candidates and evolutionary refinement (MG-087..MG-091).
#include <atomic>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"

namespace mg::evo {

struct Candidate {
    std::string id;                 // stable: "c<generation>-<index>"
    std::uint64_t seed = 0;
    Composition comp;
    double score = 0.0;
    std::vector<std::string> lineage;  // parent ids and operations
    int generation = 0;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4274: parts of this song that another engine wrote, or that are silent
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
struct MutationResult {
    bool applied = false;
    std::string description;
    std::string rewrittenTrack{};  // MG-4274: the part whose own engine wrote the bars fromBar..toBar again (from 1); empty = none
    int fromBar = 0, toBar = 0;
};
// Applies a mutation to unlocked material only; returns applied=false (candidate unchanged) when only locked material is eligible.
// earlyNotes (MG-5404, owned_bars.h): 1 = an early first note goes with its own bar, 0 = by its start tick, as in work stored before.
MutationResult mutate(Composition& c, Mutation m, RandomStream& rng, int earlyNotes = kEarlyNotesRule);

// ---------------- MG-090 crossover ----------------
struct CrossoverResult { Composition child; std::vector<std::string> log; std::vector<bool> fromB; };  // fromB: per section (MG-4274)
// Section-aligned crossover: takes whole sections (all tracks) from either parent at section boundaries; tracks
// must align by role. Repair re-sorts events, re-assigns IDs and clips notes crossing boundaries.
Result<CrossoverResult> crossover(const Composition& a, const Composition& b, RandomStream& rng, int earlyNotes = kEarlyNotesRule);
// MG-4274: the engine swaps of the child: each section has what the parent that gave it says about it.
std::vector<gen::EngineSwap> crossedEngineSwaps(const Candidate& a, const Candidate& b, const CrossoverResult& crossed);

// ---------------- MG-091 refinement ----------------
// MG-2312 (contract specs/2312-mg-2312-extends-mg-091-refinement-orchestration/contracts/refinement-trace.md):
// the note delta between two songs by stable note id (same id, different content = changed).
struct NoteDelta {
    struct Track { std::string name; int added = 0, removed = 0, changed = 0; };
    int added = 0, removed = 0, changed = 0;
    std::vector<Track> perTrack;  // track name order (the note's track after the change; before for removed)
};
NoteDelta noteDelta(const Composition& before, const Composition& after);
// One entry each time a generation replaces the best (the first batch is not an entry). Reads only.
struct RefinementTraceEntry {
    int generation = 0;
    std::string from, to;                 // previous and new best ids
    std::vector<std::string> operations;  // the new best's lineage
    NoteDelta delta;                      // previous best -> new best
    double scoreBefore = 0.0, scoreAfter = 0.0;
};
// A rule contract: a statement, a check that lists counterexamples (empty = passes) and an optional repair (returns
// true when it changed the song). Supplied by the caller; checks and repairs take no random stream.
struct Counterexample { int bar = 1; std::string track; StableId note = 0; std::string what; };
struct RuleContract {
    std::string id, statement;
    std::function<std::vector<Counterexample>(const Composition&)> check;
    std::function<bool(Composition&)> repair;  // optional
};
struct EvolutionConfig {
    int population = 20, generations = 10;
    SelectionConfig selection{8, 2, 0.3};
    double mutationRate = 0.8, crossoverRate = 0.3;
    int stagnationLimit = 3;     // generations without improvement before stopping
    double timeBudgetSeconds = 0;
    std::uint64_t seed = 1;
    // MG-2312: empty = the MG-091 run unchanged. Otherwise every scored song is checked, repaired once when its first
    // failing rule has a repair, checked again; a song that still fails gets the lowest score (never best while a
    // passing song exists) and its first counterexample is logged.
    std::vector<RuleContract> rules;
    int earlyNotes = kEarlyNotesRule;  // MG-5404: the rule of mutate and crossover; a stored campaign gives its own number
};
struct EvolutionReport {
    Candidate best;
    std::vector<double> bestPerGeneration;
    int generationsRun = 0;
    std::string stopReason;      // "generations", "stagnation", "budget", "cancelled"
    bool improved = false;
    std::vector<std::string> lineageLog;
    std::vector<RefinementTraceEntry> trace;  // MG-2312
    int verified = 0, repaired = 0, rejected = 0;  // MG-2312, with rules only
    bool bestPassesRules = true;
};
EvolutionReport evolve(const gen::ComposeRequest& base, const EvolutionConfig& cfg, const ScoreFn& score, const std::atomic<bool>* cancel = nullptr);

}  // namespace mg::evo
