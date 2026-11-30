#pragma once
// MG-286 comparative benchmark. Runs the offline arms of the frozen preregistration (docs/protocol/
// preregistration-v1.json) on an original prompt set and reports, per (arm, prompt, seed), the preregistered metric
// outcomes O1..O5, the MIDI hash, evaluations used, wall time and cost (always 0: no provider is called), then the
// paired comparisons (Wilcoxon signed-rank, Holm over the 12-cell primary family, rank-biserial r with a bootstrap
// interval; MG-285 mg::stats). Arm mapping (operationalisation of the v1 arm descriptions):
//   A0  round-1 path: prompt compiler -> algorithmic planner -> song request -> composeSong
//   A2  the same plan as round-1 plan JSON -> MGL migration 0 -> 1 -> MGL compiler (round-2 path), no critique
//   A1  A2 followed by offline critique-guided refinement (MG-281) with the shared proposal budget
//   A3  direct preset request (no plan sections) followed by the same refinement and budget
// Real-model arms (local LLM, Claude direct MGL, Claude tools, A4) are reported as blocked: no owner consent,
// credentials or budget, no provider call, mocks never count. Prompt sets are hash-checked before they are parsed;
// development mode refuses a holdout set, so the sealed holdout is read only in the owner-run final evaluation.
// Results are differences in registered conformance metrics, never quality claims. Pure C++20, no Qt, no network.
#include <atomic>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/paired_stats.h"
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
std::string promptSetSha256(std::string_view text);   // LF-normalised SHA-256 (matches scripts/protocol_check.py)
// Errors: bench.hash_mismatch (expected hash given and different; checked before parsing), bench.bad_prompts,
// bench.sealed (development mode and set "holdout"; final-evaluation mode without an expected hash or with a set
// other than "holdout").
Result<PromptSet> loadPromptSet(std::string_view text, const std::string& expectedSha256, PromptMode mode);

struct Outcome { std::string id; std::string metric; bool primary = false; };
const std::vector<Outcome>& outcomes();               // O1..O5 of preregistration v1
const std::vector<std::string>& offlineArms();        // A0, A1, A2, A3
std::vector<std::string> fitnessMetrics();            // conformance metrics of the default offline critic set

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
};
Status validateConfig(const BenchConfig& c);          // bench.bad_config

struct Cell {
    std::string arm, promptId;
    std::uint64_t seed = 0;
    std::string status;                                // "ok" | "failed"
    std::string error;
    std::map<std::string, std::optional<double>> outcomes;   // O1..O5 -> value (nullopt = unknown)
    std::string midiSha256;
    int evaluations = 0, proposals = 0, accepted = 0;
    double fitnessStart = 0.0, fitnessEnd = 0.0;
    std::string note;
    double millis = 0.0;                               // wall time (not part of the deterministic report)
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
    int prompts = 0;
    std::vector<Cell> cells;
    std::vector<ComparisonResult> comparisons;
    std::vector<stats::HolmResult> family;
    std::vector<std::string> limitations;
};

// Generates one arm for one prompt and seed and fills the cell (no comparison). bench.unknown_arm for other arms.
Result<Composition> generateArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& c, Cell* cell = nullptr);
// Errors: bench.bad_config, bench.cancelled. Failed generations are recorded as failed cells, not errors.
Result<BenchReport> runBenchmark(const PromptSet& set, const BenchConfig& c, const std::atomic<bool>* cancel = nullptr);
// Comparisons from cells (used by runBenchmark and by the committed-report check).
void computeComparisons(BenchReport& r);

Json reportToJson(const BenchReport& r);              // deterministic: no wall time
Json timingToJson(const BenchReport& r);              // wall time per arm (machine-dependent)
// Rebuilds config and cells from a report JSON and recomputes comparisons and family; bench.bad_report.
Result<BenchReport> reportFromJson(const Json& j);

}  // namespace mg::bench
