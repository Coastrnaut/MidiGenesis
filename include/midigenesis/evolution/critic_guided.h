#pragma once
// MG-281 critic-guided evolution. A structured critique (schema "midigenesis.critique" v1; produced offline from
// MG-272 metric localization, by a protocol-test double, or by an owner-enabled model provider and supplied as
// JSON) is converted into localized candidate operators: an MG-277 mutation target (track, bars) plus the catalog
// operators of the family that matches the finding's area. Critic-guided search draws findings by severity and
// applies their operators inside their regions; the random-mutation baseline draws uniformly from the whole
// catalog over the whole piece. Both arms share the start piece, fitness, seed, budget (proposals) and
// acceptance rule (keep a proposal only when the fitness rises), so the ablation compares target choice alone.
// The fitness is a metric or critic score, never a measure of musical quality. Real-provider results are
// reported in a separate section; mocks are labelled protocol tests. No provider call happens here.
// Pure C++20, no Qt, no network; deterministic per seed.
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/mutation_catalog.h"

namespace mg::evo {

inline constexpr const char* kCritiqueSchema = "midigenesis.critique";
inline constexpr int kCritiqueVersion = 1;
inline constexpr std::size_t kMaxCritiqueFindings = 64;
inline constexpr std::size_t kMaxFindingText = 500;
inline constexpr std::size_t kMaxFindingId = 64;
inline constexpr int kMaxCriticBudget = 100000;
inline constexpr std::size_t kMaxCriticSeeds = 64;

enum class CritiqueArea { Melody, Rhythm, Harmony, Arrangement, Expression };
std::string critiqueAreaName(CritiqueArea a);               // "melody", ...
Result<CritiqueArea> critiqueAreaFromName(const std::string& s);
MutationFamily familyForArea(CritiqueArea a);               // melody->motif, rhythm->rhythm, ...

enum class CritiqueSource { Offline, Mock, Model };
std::string critiqueSourceName(CritiqueSource s);           // "offline", "mock", "model"

struct CritiqueFinding {
    std::string id;            // non-empty, unique, <= 64 chars
    CritiqueArea area = CritiqueArea::Melody;
    int track = -1;            // -1 = any unlocked track (automatic choice by seed)
    int startBar = 0;          // 0-based
    int bars = 1;              // >= 1
    double severity = 0.5;     // [0, 1]
    std::string metric;        // optional registered metric id
    std::string text;          // <= 500 chars
};

struct Critique {
    CritiqueSource source = CritiqueSource::Offline;
    std::string provider;      // provider name (mock/model), empty offline
    std::string model;         // model id (model), empty otherwise
    std::vector<CritiqueFinding> findings;  // 0..64
};

// Strict parser: unknown top-level or finding keys, wrong types, out-of-range values, duplicate ids, unregistered
// metric ids or too many findings -> critique.invalid naming the first problem.
Result<Critique> critiqueFromJson(const Json& j);
Json critiqueToJson(const Critique& c);
// JSON Schema (draft 2020-12 subset) of the critique object for provider structured output.
Json critiqueJsonSchema();

struct LocalizedOperator {
    std::string findingId;
    MutationTarget target;
    std::vector<std::string> ops;   // catalog ids of the matching family that fit the target track
    double weight = 0.0;            // = severity
};
struct FindingRejection {
    std::string findingId;
    std::string reason;             // bad_region | locked | no_operator | zero_severity
    std::string detail;
};
struct OperatorPlan {
    std::vector<LocalizedOperator> operators;   // finding order
    std::vector<FindingRejection> rejections;   // finding order
};
OperatorPlan critiqueToOperators(const Critique& critique, const Composition& c, int earlyNotes = kEarlyNotesRule);  // MG-5404: the rule of its targets

struct OfflineCriticConfig {
    std::vector<std::string> metrics;  // registered metric ids; empty = default conformance set
    double flagThreshold = 0.15;       // MG-272 localization threshold
};
std::vector<std::string> defaultOfflineCriticMetrics();
// Flagged bar and track slices of each metric become findings (severity = flag confidence), ranked by severity
// (then metric order, then slice order), at most 64. Source "offline". Unknown metric ids are skipped.
Critique offlineCritique(const Composition& c, const OfflineCriticConfig& cfg = {});

struct CriticSearchConfig {
    int budget = 100;                       // proposals per run (1..100 000)
    std::vector<std::uint64_t> seeds = {1}; // ablation seeds (1..64); single runs use seeds.front()
    std::string fitnessLabel = "caller-supplied fitness";
};

struct SearchRun {
    std::string arm;                // "guided" | "random"
    std::uint64_t seed = 0;
    double initial = 0.0, final = 0.0, improvement = 0.0;
    int proposals = 0, evaluations = 0, accepted = 0, refused = 0;
    std::string stopReason;         // "budget" | "cancelled"
    std::vector<std::string> acceptedOps;  // "<findingId|*>:<op>" in acceptance order
    Composition best;
};

// Errors: critic.bad_config, critic.no_operators, critic.cancelled.
Result<SearchRun> critiqueGuidedSearch(const Composition& start, const OperatorPlan& plan, int budget, std::uint64_t seed, const ScoreFn& fitness,
                                       const std::atomic<bool>* cancel = nullptr);
Result<SearchRun> randomMutationSearch(const Composition& start, int budget, std::uint64_t seed, const ScoreFn& fitness,
                                       const std::atomic<bool>* cancel = nullptr);

struct AblationRow {
    std::uint64_t seed = 0;
    SearchRun guided, random;
};
struct AblationReport {
    std::string fitnessLabel;
    std::string critiqueSource;     // offline | mock | model
    std::string sourceLabel;        // provenance sentence (mock = protocol test, not a real model)
    std::string provider, model;    // as named by the critique (empty offline)
    int budget = 0;
    int operators = 0;
    std::vector<FindingRejection> rejections;
    std::vector<AblationRow> rows;
    double meanGuided = 0.0, meanRandom = 0.0;
    int wins = 0, ties = 0, losses = 0;   // guided vs random improvement, tie within 1e-9
    bool equalBudgets = true;
    std::string section;            // "offline" (offline/mock critiques) or "real_provider" (model critiques)
    std::string realProviderStatus; // "not run: ..." unless the critique source is model
    std::string disclaimer;
};
Result<AblationReport> runCriticAblation(const Composition& start, const Critique& critique, const CriticSearchConfig& cfg, const ScoreFn& fitness,
                                         const std::atomic<bool>* cancel = nullptr);
// Canonical JSON (no compositions, no timing): offline and real-provider results in separate sections.
Json ablationToJson(const AblationReport& r);

}  // namespace mg::evo
