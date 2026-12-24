#pragma once
// MG-286 comparative benchmark. Runs the offline arms of the frozen preregistration (docs/lab/engineering/protocol/
// preregistration-v1.json) on an original prompt set and reports, per (arm, prompt, seed), the preregistered metric
// outcomes O1..O5, the MIDI hash, evaluations used, wall time and cost (always 0: no provider is called), then the
// paired comparisons (Wilcoxon signed-rank, Holm over the 12-cell primary family, rank-biserial r with a bootstrap
// interval; MG-285 mg::stats). Arm mapping (operationalisation of the v1 arm descriptions):
//   A0  round-1 path: prompt compiler -> algorithmic planner -> song request -> composeSong
//   A2  the same plan as round-1 plan JSON -> MGL migration 0 -> 1 -> MGL compiler (round-2 path), no critique
//   A1  A2 followed by offline critique-guided refinement (MG-281) with the shared proposal budget
//   A3  direct preset request (no plan sections) followed by the same refinement and budget
// Real-model arms (local LLM, Claude direct MGL, Claude tools, A4) are reported as blocked in the offline benchmark;
// since the owner decision of 2026-12-01 they can be run through generateRealArm with an injected ai::ModelProvider
// (the developer tool tests/tools/real_validation.cpp builds the real chains; the core never opens a connection),
// under one matched budget for every real arm; mocks never count. Prompt sets are hash-checked before they are parsed;
// development mode refuses a holdout set, so the sealed holdout is read only in the owner-run final evaluation.
// Results are differences in registered conformance metrics, never quality claims. Pure C++20, no Qt, no network.
#include <atomic>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/analysis/paired_stats.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::bench {

inline constexpr const char* kReportSchema = "midigenesis.comparative-benchmark";
inline constexpr int kReportVersion = 1;
inline constexpr const char* kDisclaimer =
    "Differences in registered conformance metrics between offline arms on original tuning prompts. They are not "
    "measures of musical quality, not listener judgements, not the preregistered confirmatory holdout analysis, and "
    "not comparisons with any other product.";

enum class PromptMode { Development, FinalEvaluation };

struct Prompt {
    std::string id;
    std::string text;
    std::optional<std::string> genreHint;
    std::optional<double> tempoHint;
};
struct PromptSet {
    std::string set;          // "tuning" | "holdout"
    std::string sha256;       // of the LF-normalised file bytes
    std::vector<Prompt> prompts;
};
std::string promptSetSha256(std::string_view text);   // LF-normalised SHA-256 (matches `mg_repo_check protocol`)
// Errors: bench.hash_mismatch (expected hash given and different; checked before parsing), bench.bad_prompts,
// bench.sealed (development mode and set "holdout"; final-evaluation mode without an expected hash or with a set
// other than "holdout").
Result<PromptSet> loadPromptSet(std::string_view text, const std::string& expectedSha256, PromptMode mode);

struct Outcome { std::string id; std::string metric; bool primary = false; };
const std::vector<Outcome>& outcomes();               // O1..O5 of preregistration v1
const std::vector<std::string>& offlineArms();        // A0, A1, A2, A3
std::vector<std::string> fitnessMetrics();            // conformance metrics of the default offline critic set
// MG-720 (R6-011): the constraint set an offline arm compiles from a prompt (Round 1 key and tempo grammars, round-2
// genre, hints applied as in the MG-286 cells) and the refinement fitness (mean of the known fitnessMetrics()).
ai::ConstraintSet constraintsForPrompt(const Prompt& p);
double offlineFitness(const Composition& c);

struct BlockedArm { std::string id; std::string description; std::string status; std::string reason; };
const std::vector<BlockedArm>& blockedArms();         // local LLM, Claude direct MGL, Claude tools, A4

struct BenchConfig {
    std::vector<std::uint64_t> seeds = {2026, 7, 99};
    std::vector<std::string> arms = {"A0", "A1", "A2", "A3"};   // subset of offlineArms() (diagnostic runs)
    int critiqueBudget = 24;                           // proposals per cell for A1 and A3 (1..10 000)
    int maxPrompts = 0;                                // 0 = all
    int resamples = 10000;                             // preregistered
    std::uint64_t bootstrapSeed = 20261130;            // preregistered
    double alpha = 0.05;
    bool themeBelowEntryEnergy = false;  // MG-3844: true makes the songs of A0 and A3 by the rule of a report from before it; not written to the report
};
Status validateConfig(const BenchConfig& c);          // bench.bad_config

// MG-1255: one plan answer of a model-arm cell checked by the strict compile (the first answer, then each repair answer;
// tool calls inside one answer are not turns). Errors only: formatted lines as in Cell::error, at most
// MG-3103: every error, so the list length equals the count (no cut; the MGL reader's own bound and its "too many
// diagnostics" line still apply). Never the prompt, the plan text or the answer.
struct TurnRecord {
    int turn = 0;                          // 1-based
    std::string kind;                      // "first" | "repair"
    bool accepted = false;                 // yes/no: this plan answer passed its checks (Cell::accepted is a count)
    std::vector<std::string> diagnostics;  // every error (MG-3103); size() == diagnosticCount
    int diagnosticCount = 0;
    bool operator==(const TurnRecord&) const = default;
};

struct Cell {
    std::string arm, promptId;
    std::uint64_t seed = 0;
    std::string status;                                // "ok" | "failed"
    std::string error;
    std::map<std::string, std::optional<double>> outcomes;   // O1..O5 -> value (nullopt = unknown)
    std::string midiSha256;
    // `accepted` counts the refinement proposals the search kept. It is not a number of accepted songs; arms without
    // refinement have 0.
    int evaluations = 0, proposals = 0, accepted = 0;
    double fitnessStart = 0.0, fitnessEnd = 0.0;
    std::string note;
    double millis = 0.0;                               // wall time (not part of the deterministic report)
    // real-model arms only (real == true): measured provider usage of this cell
    bool real = false;
    bool mock = false;                                 // scripted mock (protocol test): never a result
    std::string model;                                 // response model reported by the provider
    int requests = 0, repairs = 0, toolCalls = 0;
    std::int64_t inputTokens = 0, outputTokens = 0, reasoningTokens = 0, cacheWriteTokens = 0, cacheReadTokens = 0;
    bool usageComplete = true;                         // every response reported usage
    double usd = 0.0;                                  // computed by the caller from the official price (0 for local)
    std::string mglSha256;                             // the accepted plan text
    std::vector<std::string> stopReasons;              // per request
    std::vector<TurnRecord> turns;                     // MG-1255: per checked plan answer (report key "turns")
    // MG-1982, model arms: flags of the cell's song (report key "flags", absent without flags). A cell with a flag that counts apart keeps
    // its status and values, but the arm summary counts it as "flagged" and not as "ok".
    std::vector<mgl::SongFlag> flags;
    // MG-4274: parts of the cell's song, as first composed, that another engine wrote, or that are silent (report key "engine_swaps",
    // absent without a swap).
    std::vector<gen::EngineSwap> engineSwaps;
};

struct ComparisonResult {
    std::string comparison, outcome, metric;
    bool primary = false;
    bool run = false;
    std::string note;
    int pairs = 0, excluded = 0;
    double meanDifference = 0.0;
    stats::SignedRank test;
    double r = 0.0;
    stats::BootstrapInterval ci;
    double holmAdjustedP = 1.0;
    bool holmRejected = false;
};

struct BenchReport {
    BenchConfig config;
    std::string promptSet, promptSha256;
    std::string catalogVersion;  // mutation operators of the refined arms; empty in older reports, which do not name it
    int prompts = 0;
    std::vector<Cell> cells;
    std::vector<ComparisonResult> comparisons;
    std::vector<stats::HolmResult> family;
    std::vector<std::string> limitations;
    Json realRun;                                      // metadata of a real-model run (null for offline-only reports)
};

// MG-2939: the A2 realisation of a plan (ai::planToJson, mgl::migrateJson, mgl::fromJson, mgl::compile with the seed and
// no engine fallback), the exact path arms A1 and A2 take after planning. Error: bench.generation_failed.
Result<Composition> realisePlanThroughMgl(const ai::SongPlan& plan, std::uint64_t seed);
// Generates one arm for one prompt and seed and fills the cell (no comparison). bench.unknown_arm for other arms.
Result<Composition> generateArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& c, Cell* cell = nullptr);
// Errors: bench.bad_config, bench.cancelled. Failed generations are recorded as failed cells, not errors.
Result<BenchReport> runBenchmark(const PromptSet& set, const BenchConfig& c, const std::atomic<bool>* cancel = nullptr);
// Comparisons from cells (used by runBenchmark and by the committed-report check).
void computeComparisons(BenchReport& r);

// ---------------- real-model arms (owner, 2026-12-01: "Build + Qwen + Claude") ----------------
// The provider is injected (any ai::ModelProvider; the core never opens a connection). Every real arm runs the same
// procedure under the same budget: the same system prompt (an instruction plus the MG-163 MGL reference), the same
// user text (the prompt and its hints), the same max_tokens and repair count; the plan the model answers is compiled with
// the cell's seed by the MGL compiler. Arms differ only in the provider and in whether the two read-only MGL tools are
// offered. A4 is the claude-direct-mgl plan followed by the A1 critique refinement with the shared proposal budget
// (no further request). Scripted mocks are refused unless the budget allows them (protocol tests); mocks never count.
enum class RealArmMode { DirectMgl, ToolLoop };
struct RealArm {
    std::string id;           // local-llm | local-llm-tools | claude-direct-mgl | claude-tools
    std::string provider;     // "local" | "claude"
    RealArmMode mode = RealArmMode::DirectMgl;
    std::string description;
};
const std::vector<RealArm>& realArms();
const RealArm* findRealArm(const std::string& id);
struct RealArmBudget {
    int maxTokens = 8192;          // per request, every arm and provider
    int maxRepairs = 2;            // repair turns after an unparsable or uncompilable answer, every arm
    int maxToolIterations = 6;     // provider calls per tool loop (tool arms only)
    bool allowMock = false;        // protocol tests only; a mock cell is marked and never a result
};
Status validateRealBudget(const RealArmBudget& b);   // bench.bad_config
std::string realArmSystemPrompt();                    // identical for every real arm
std::string realArmUserText(const Prompt& p);         // identical for every real arm
std::vector<ai::ClientTool> realArmTools(std::uint64_t seed);   // mgl_check, mgl_engines (read only)
std::string extractMgl(const std::string& answer);    // the MGL (or JSON) document inside a model answer
// Generates one real-arm cell. Provider failures are recorded in the cell (status failed, error = failure code) and
// returned as an error; *mglOut receives the accepted plan text. bench.unknown_arm, bench.mock_refused.
Result<Composition> generateRealArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& c, const RealArmBudget& b,
                                    ai::ModelProvider& provider, Cell* cell, std::string* mglOut = nullptr);
// A4 from an accepted claude-direct-mgl composition: the A1 refinement with c.critiqueBudget; fills the cell.
void refineToA4(Composition piece, const Prompt& p, std::uint64_t seed, const BenchConfig& c, const Cell& source, Cell* cell);

Json reportToJson(const BenchReport& r);              // deterministic: no wall time
Json timingToJson(const BenchReport& r);              // wall time per arm (machine-dependent)
// Rebuilds config and cells from a report JSON and recomputes comparisons and family; bench.bad_report.
// MG-3103: what is wrong with a cell's turns, one line per broken rule ("cell <arm> <prompt> seed <n> turn <k>: ...");
// empty for a cell without turns. Rules: the list length equals the count; turns are numbered 1, 2, ...; turn 1 is
// "first", later turns are "repair"; only the last turn may be accepted; a turn that is not accepted has at least one
// diagnostic and an accepted turn has none.
std::vector<std::string> turnRecordDefects(const Cell& c);
// Reads a report written by reportToJson. Errors: bench.bad_report; bench.turns_incomplete (MG-3103: a cell whose turns
// break a rule of turnRecordDefects; the message is the first defect).
Result<BenchReport> reportFromJson(const Json& j);

}  // namespace mg::bench
