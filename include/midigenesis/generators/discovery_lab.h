#pragma once
// MG-255 generator discovery lab (Qt-free, offline, deterministic, bounded). A research cycle starts from a declarative
// brief (question, hypothesis, author, target bands on registered symbolic metrics, a search space over registered
// strategies, a seed and a budget). The lab enumerates a candidate batch (strategy x parameter sample x seed; data
// only), checks every candidate (typed refusal, valid notes, identical re-run, complete provenance), measures the
// symbolic metrics of a single-track composition in the catalog fixture context, ranks valid candidates by Pareto
// fronts against the bands (MG-274, unknowns incomparable), draws a shortlist that skips semantic near-duplicates
// (MG-253 descriptor) and reports everything with provenance. A cycle is successful when at least one valid candidate
// lies inside every band. Reviews (data) authorize promotion of shortlisted in-band candidates of successful cycles
// into an isolated preset collection that nothing in the product reads implicitly.
//
// The lab never loads or runs code, launches processes, contacts a model or the network: briefs, reviews and
// promoted collections are closed-schema JSON, and code-like keys are refused. "Claude-assisted" research is
// recorded only as authorship provenance of a brief. Values are measurements against stated bands, never quality
// judgements; no listening is performed or implied.
//
// Lineage (register): generate-and-test composition loops (S043, S051), functional taxonomy of generators (S044),
// creator-relevant reporting without proxy quality claims (S063); ranking S111 via MG-274, diversity S032 via MG-253.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/semantic_diversity.h"

namespace mg::gen {

inline constexpr const char* kLabBriefSchema = "midigenesis.lab.brief";
inline constexpr const char* kLabReportSchema = "midigenesis.lab.report";
inline constexpr const char* kLabReviewSchema = "midigenesis.lab.review";
inline constexpr const char* kLabPromotedSchema = "midigenesis.lab.promoted";
inline constexpr int kLabVersion = 1;
inline constexpr int kLabMaxBudget = 256;
inline constexpr int kLabMaxStrategies = 32;
inline constexpr std::size_t kLabMaxSeeds = 8;
inline constexpr int kLabMaxSamples = 8;
inline constexpr std::size_t kLabMaxTargets = 6;
inline constexpr int kLabMaxBars = 16;
inline constexpr std::size_t kLabShortlist = 5;
inline constexpr const char* kLabDisclaimer =
    "Values are measurements of generated note data against the stated bands; they are not quality judgements, and no listening was performed.";

struct LabTarget {
    std::string metric;
    double low = 0.0, high = 1.0;  // band on the normalized 0..1 scale
    double weight = 1.0;
    std::string origin;            // "explicit" or "calibrated:<style>"
    // Filled by runLabCycle:
    std::string units;             // MG-1265: "semitones" when the metric's raw units are semitones, else empty
    double rawScale = 0.0;         // MG-1265: N of the registry formula "min(1, raw / N)"; 0 = no raw band
    std::string scope;             // MG-1272: "whole_piece" (calibrated) or "as_stated" (explicit)
};

struct LabSpace {
    std::vector<std::string> strategies;  // explicit ids (optional)
    std::string category;                 // filter (optional)
    std::optional<TrackRole> role;        // filter and candidate role (optional; default: the strategy's first role)
    int maxStrategies = kLabMaxStrategies;
    int samples = 1;                      // parameter samples per strategy; sample 0 = declared defaults
    std::vector<std::uint64_t> seeds;     // 1..8
};

struct LabBrief {
    std::string id, question, hypothesis, author;
    std::uint64_t seed = 1;  // parameter sampling
    int bars = 8;
    std::vector<LabTarget> targets;  // expanded (calibrated entries become one target per metric)
    LabSpace space;
    int budget = 64;
    std::string factor;  // MG-2138 (optional): the strategy parameter that the hypothesis is about
};

enum class CandidateStatus { Valid, Refused, Invalid, Unstable };
std::string candidateStatusName(CandidateStatus s);  // valid | refused | invalid | unstable

struct LabCandidate {
    std::string id;  // <brief>-NNN (enumeration index)
    std::string strategy;
    int version = 0;
    TrackRole role = TrackRole::Lead;
    std::map<std::string, double> params;  // resolved (every declared parameter)
    std::uint64_t seed = 0;
    CandidateStatus status = CandidateStatus::Valid;
    std::string reason;
    std::string fingerprint;
    std::size_t notes = 0;
    std::vector<std::optional<double>> metricValues;     // per target, normalized; nullopt = unknown
    std::vector<std::optional<double>> objectiveValues;  // per target (MG-274 Target value); nullopt = unknown
    std::vector<std::optional<double>> rawValues;        // MG-1265: per target, raw value in spec units; nullopt = unknown
    int sample = 0;              // MG-1261: parameter sample index (0 = declared defaults)
    std::string noEffectOf;      // MG-1261: id of the default candidate with the same fingerprint (sampled values had no effect)
    int front = -1;        // Pareto front (valid candidates), -1 otherwise
    std::size_t rank = 0;  // 1-based rank among valid candidates, 0 otherwise
    // MG-2132: "drum_fill" or "drum_groove" when the cycle holds drum fills and grooves (each ranked only within its
    // class, rank and front then within the class); empty otherwise (one ranking).
    std::string rankClass;
    bool insideAll = false;
    // MG-2138: later valid candidates that differ only in the seed and have the same fingerprint. They are not measured,
    // ranked or listed; this candidate stands for them.
    struct SkippedSeed { std::string id; std::uint64_t seed = 0; };
    std::vector<SkippedSeed> sameNotes;
};

struct LabReport {
    std::string brief, question, hypothesis, author;
    std::uint64_t seed = 1;
    int bars = 8, budget = 0;
    std::vector<LabTarget> targets;
    std::size_t strategies = 0, combinations = 0, evaluated = 0, notEvaluated = 0;
    std::size_t valid = 0, refused = 0, invalid = 0, unstable = 0;
    bool successful = false;
    std::vector<LabCandidate> candidates;  // enumeration order
    std::vector<std::string> shortlist;    // candidate ids, rank order
    std::size_t noEffect = 0;              // MG-1261: flagged candidates
    // MG-2132: parameter dead zones. Valid candidates of one strategy, role and seed with the same output (fingerprint)
    // but different parameter values; per differing parameter the lowest and highest value of the group.
    struct DeadZone {
        std::string strategy;
        TrackRole role = TrackRole::Lead;
        std::uint64_t seed = 0;
        std::vector<std::string> candidates;                         // enumeration order
        std::map<std::string, std::pair<double, double>> params;     // name -> (low, high)
    };
    std::vector<DeadZone> deadZones;
    std::map<std::string, std::optional<bool>> seedSensitivity;  // MG-1262: per strategy; nullopt = unknown
    struct ScopeWarning { std::string metric, origin, scope; TrackRole role = TrackRole::Lead; };
    std::vector<ScopeWarning> scopeWarnings;  // MG-1272
    // MG-2138: skipped seed duplicates. combinations = evaluated + duplicates + notEvaluated.
    std::size_t duplicates = 0;
    // MG-2138: a band that gives every valid candidate with a known value (two or more) the same score.
    struct BandWarning { std::string metric; double low = 0.0, high = 1.0; std::size_t candidates = 0; double score = 0.0; };
    std::vector<BandWarning> bandWarnings;
    // MG-2138: set when the brief names a factor that no strategy has ("not_a_parameter") or that has one value only in
    // the valid candidates of every strategy ("unvaried").
    struct FactorWarning { std::string factor, reason; };
    std::optional<FactorWarning> factorWarning;
    // The candidate with this id; the id of a skipped duplicate gives the candidate that stands for it. Null if unknown.
    const LabCandidate* candidate(const std::string& id) const;
};

struct LabDecision { std::string candidate; bool promote = false; std::string note; };
struct LabReview { std::string cycle, reviewer; std::vector<LabDecision> decisions; };

struct PromotedPreset {
    std::string cycle, candidate, strategy;
    int version = 0;
    TrackRole role = TrackRole::Lead;
    std::map<std::string, double> params;
    std::uint64_t seed = 0;
    int bars = 8;
    std::string fingerprint, reviewer, note;
};

// Errors (all "lab.*"): bad_json, bad_schema, bad_version, code_field, unknown_key, bad_id, bad_brief, bad_bars,
// budget, bad_target, too_many_targets, unknown_metric, not_symbolic, insufficient_calibration, unknown_strategy,
// disabled_strategy, role_mismatch, empty_space, too_many_strategies, too_many_seeds, too_many_samples, bad_review,
// review_mismatch, cycle_unsuccessful, unknown_candidate, failed_checks, not_shortlisted, outside_targets,
// bad_promoted, not_reproduced.
Result<LabBrief> parseLabBrief(const Json& doc);
Result<LabBrief> parseLabBriefText(std::string_view text);
Result<LabReport> runLabCycle(const LabBrief& b, const GeneratorRegistry& reg = GeneratorRegistry::builtin());
Json labReportJson(const LabReport& r);
std::string labReportMarkdown(const LabReport& r);

Result<LabReview> parseLabReview(const Json& doc);
// Promote decisions only: the cycle must be successful and every promoted candidate valid, shortlisted and in band.
Result<std::vector<PromotedPreset>> promoteCandidates(const LabReport& r, const LabReview& review);
Json promotedJson(const std::vector<PromotedPreset>& presets);
Result<std::vector<PromotedPreset>> parsePromoted(const Json& doc);
// Re-runs the preset's strategy in the lab context and compares version and fingerprint.
Status reproducePreset(const PromotedPreset& p, const GeneratorRegistry& reg = GeneratorRegistry::builtin());

// MG-1232: the shortlist near-duplicate decision shared by runLabCycle and the class report. A candidate is admitted
// unless its descriptor lies strictly closer than `threshold` to an already kept descriptor; `nearest` (optional)
// receives the smallest distance to the kept set (1.0 when nothing is kept yet).
bool shortlistAdmits(const SemanticDescriptor& d, const std::vector<SemanticDescriptor>& kept,
                     double threshold = kNearDuplicateDistance, double* nearest = nullptr);
// MG-1272: the scope of a band and whether it must be warned about. Calibrated origins ("calibrated:<style>") are
// whole-piece bands (MG-273 calibrates on whole songs); explicit bands are "as_stated". A whole-piece band measured on
// single-role material (`material` set) is warned about; whole-song material (nullopt) is not.
struct LabBandScope { std::string scope; bool warn = false; };
LabBandScope labBandScope(const std::string& origin, std::optional<TrackRole> material);
// The input a lab candidate runs with: catalog fixture context and register range of the role, `bars` bars.
StrategyInput labCandidateInput(const StrategyInfo& info, TrackRole role, int bars, const std::map<std::string, double>& params);

}  // namespace mg::gen
