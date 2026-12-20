#pragma once
// MG-274 multiobjective ranking. Candidates (id + metric values) are ranked by Pareto non-dominated fronts over
// chosen objectives on a common 0..1 scale (more / less / target band; higher = closer to the stated preference,
// never "better music"), with an explicit unknown policy, crowding distance (Deb et al. 2002, register S111), a
// preference-aware score applied only inside a front, and a diversity archive. Unknown values are never scored
// as 0 by default. Existing scoring (compositeScore, weight profiles) is unchanged. Qt-free, deterministic.
// MG-647 adds the objective-conflict diagnostic, one unknown-policy function used by every ranker, and the selectable
// composite, Chebyshev and weight-sweep rankers (selectCandidates).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"

namespace mg::analysis {

inline constexpr const char* kRankingSchemaVersion = "mg.ranking.v1";
// The rank order, also emitted as "order" by rankingJson. Fronts come first (a dominated candidate never ranks above
// one that dominates it). Inside a front the weighted preference score decides first (candidates with no known
// weighted objective last); crowding distance (descending, boundary members infinite) only breaks exact score ties,
// then the id. Crowding therefore does not retain diversity by itself: diversity is kept by the separate archive,
// which walks this order and accepts a candidate only when its RMS distance to every archived one is >=
// archiveMinDistance; the archive never reorders `ranked`.
inline constexpr const char* kRankingOrder = "front asc, preference_score desc (none last), crowding desc, id asc";

enum class ObjectiveSense { More, Less, Target };
std::string senseName(ObjectiveSense s);  // "more", "less", "target"

struct Objective {
    std::string metricId;
    ObjectiveSense sense = ObjectiveSense::More;
    double weight = 1.0;  // >= 0, finite
    double low = 0.0;     // Target only: 0 <= low <= high <= 1
    double high = 1.0;
};

// Incomparable (default): a pair with an unknown objective on either side is incomparable.
// Pessimistic: an unknown counts as -1 (below every known value; two unknowns are equal).
enum class UnknownPolicy { Incomparable, Pessimistic };
std::string unknownPolicyName(UnknownPolicy p);  // "incomparable", "pessimistic"

struct RankCandidate {
    std::string id;
    std::vector<MetricValue> metrics;  // a metric missing here counts as unknown
};

struct RankingOptions {
    std::vector<Objective> objectives;
    UnknownPolicy unknownPolicy = UnknownPolicy::Incomparable;
    std::size_t archiveSize = 5;
    double archiveMinDistance = 0.05;  // RMS distance on the common scale
};

struct RankedCandidate {
    std::size_t index = 0;  // position in the input
    std::string id;
    int front = 0;          // 0 = non-dominated
    std::vector<std::optional<double>> objectiveValues;  // per objective, common scale
    std::vector<std::string> unknownObjectives;          // metric ids
    double crowding = 0.0;                               // +infinity for front boundary members
    std::optional<double> preferenceScore;               // weighted mean of known objective values
    double knownWeightShare = 0.0;
    std::size_t rank = 0;                                // position in the order
    std::size_t dominatedBy = 0;                         // number of candidates dominating it
};

// MG-647: the one unknown-policy decision point. Every ranker (Pareto dominance, composite preference score, Chebyshev,
// weight sweep) and the conflict diagnostic obtain the value they use for one objective of one candidate here.
// Incomparable (rule "exclude", default): an unknown stays absent (left out of its objective and counted, never 0).
// Pessimistic (legacy, explicit opt-in only): an unknown becomes -1, below every known value on the 0..1 scale.
std::optional<double> policyValue(const std::optional<double>& v, UnknownPolicy p);
std::string unknownPolicyRule(UnknownPolicy p);  // "exclude: ..." / "pessimistic: ..."
// "incomparable", "exclude" (alias of incomparable) or "pessimistic"; anything else ranking.bad_options.
Result<UnknownPolicy> unknownPolicyFromName(const std::string& name);

// Kendall tau-b over the indices where both x and y have a value. reason: "" (tau set), "too_few" (n < 2) or
// "constant" (no variation in x or y over those n); tau is absent exactly when reason is non-empty.
struct KendallTau {
    std::size_t n = 0;
    std::optional<double> tau;
    std::string reason;
};
KendallTau kendallTauB(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y);

struct ObjectivePairConflict {
    std::size_t a = 0, b = 0;  // objective indices, a < b
    std::string metricA, metricB;
    std::size_t n = 0;          // candidates with a resolved value in both objectives
    std::optional<double> tau;  // Kendall tau-b; absent when not estimable
    bool conflicting = false;   // tau present and < 0
    std::string reason;         // "", "too_few", "constant"
};
struct ObjectiveMissingness {
    std::string metricId;
    std::size_t known = 0, unknown = 0;  // raw counts, independent of the policy; known + unknown = pool size
    double rate = 0.0;                   // unknown / pool size, 0 for an empty pool
};
// Objective-conflict diagnostic, computed by rankCandidates before the Pareto sort and carried by every report.
struct ConflictDiagnostic {
    std::size_t candidates = 0;
    std::size_t frontSize = 0;  // size of the first Pareto front (0 for an empty pool)
    std::vector<ObjectivePairConflict> pairs;  // (a, b) ascending
    std::vector<ObjectiveMissingness> missingness;  // per objective, in objective order
    double missingRate = 0.0;  // all unknown values / (pool size x objective count), 0 when that is 0
    UnknownPolicy policy = UnknownPolicy::Incomparable;
};

// MG-1231: what the diversity archive did with one ranked candidate. kept: archived; merged: rejected because its RMS
// objective distance to the archived candidate `mergedInto` is below archiveMinDistance (the first such one, `distance`);
// archive_full: not looked at because the archive was full; all_unknown: every objective unknown. Explained (with musical
// similarity and per-class rates) by explainArchiveMerges in diversity.h.
struct ArchiveDecision {
    std::size_t index = 0;  // input index
    std::string id;
    std::string decision;   // kept | merged | archive_full | all_unknown
    std::optional<std::size_t> mergedInto;  // input index, merged only
    double distance = 0.0;
};

struct RankingResult {
    std::vector<RankedCandidate> ranked;           // rank order
    std::vector<std::vector<std::size_t>> fronts;  // input indices per front, ascending
    std::vector<std::size_t> archive;              // input indices, rank order
    std::vector<ArchiveDecision> archiveDecisions; // MG-1231: one per ranked candidate, rank order (not in rankingJson)
    UnknownPolicy policy = UnknownPolicy::Incomparable;
    std::string note;
    ConflictDiagnostic diagnostic;                 // MG-647
};

// 1 inside [low, high] for Target, else max(0, 1 - d / max(0.1, high - low)); More -> v; Less -> 1 - v.
// nullopt when v is null or unknown.
std::optional<double> objectiveValue(const Objective& o, const MetricValue* v);
// a dominates b: a >= b on every objective and a > b on at least one (unknowns per policy).
bool objectiveDominates(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b, UnknownPolicy p);

// Ranks in kRankingOrder (score first inside a front, crowding as tie-break) and fills the diversity archive.
// Errors: ranking.no_objectives, ranking.unknown_metric, ranking.bad_options.
Result<RankingResult> rankCandidates(const std::vector<RankCandidate>& candidates, const RankingOptions& o);

// Target objectives from the sufficient MG-273 calibrated targets of `style` for the given metric ids.
std::vector<Objective> objectivesFromCalibration(const CalibrationProfile& p, const std::string& style, const std::vector<std::string>& metricIds);

// Oracle fixture: n synthetic candidates with values on a 0.1 grid for the three metric ids used as labels
// (pitch.range_semitones, rhythm.syncopation, texture.polyphony_mean), about 10% unknown; fixed-seed LCG.
// Synthetic numbers only, not metric computations.
std::vector<RankCandidate> syntheticRankingCandidates(std::size_t n = 240, std::uint64_t seed = 274);
std::vector<Objective> syntheticRankingObjectives();

// Includes the MG-647 "diagnostic" object (additive; all MG-274 keys unchanged).
std::string rankingJson(const RankingResult& r, const RankingOptions& o);

// ---------------- MG-647 selectable rankers ----------------
inline constexpr const char* kSelectionSchemaVersion = "mg.selection.v1";
// pareto: the rankCandidates order (default, unchanged); composite: weighted mean of resolved values, descending;
// chebyshev: weighted worst shortfall from the ideal point 1, ascending; sweep: Chebyshev over a simplex weight grid,
// most wins first, then mean rank. MG-1230: in the Chebyshev order of the chebyshev ranker and of every sweep vector, a
// candidate never follows one it weakly dominates among exactly equal scores (objectiveDominates on the policy-resolved
// values); ties without a dominance pair keep "more resolved objectives first, then id". So neither ranker places a
// candidate above one that weakly dominates it. Scores and the mg.selection.v1 keys are unchanged.
enum class RankerKind { Pareto, Composite, Chebyshev, Sweep };
std::string rankerName(RankerKind k);
Result<RankerKind> rankerFromName(const std::string& name);  // else ranking.bad_options

// max over objectives with weight > 0 and a resolved value of (w / sum of positive w) * (1 - v); absent when none.
std::optional<double> chebyshevScore(const std::vector<std::optional<double>>& resolved, const std::vector<double>& weights);
// Every vector of m multiples of 1/steps summing to 1, first component descending (deterministic);
// C(steps + m - 1, m - 1) vectors. Empty for m == 0 or steps == 0.
std::vector<std::vector<double>> simplexWeightGrid(std::size_t m, std::size_t steps);
inline constexpr std::size_t kMaxSweepVectors = 10000;

struct SelectionOptions {
    RankingOptions ranking;
    RankerKind ranker = RankerKind::Pareto;
    std::size_t sweepSteps = 4;
};
struct SelectedCandidate {
    std::size_t index = 0;
    std::string id;
    std::size_t rank = 0;
    int front = 0;
    std::optional<double> score;  // pareto/composite: preference score; chebyshev: Chebyshev score; sweep: mean rank
    std::size_t resolvedObjectives = 0;
    std::vector<std::optional<double>> values;  // policy-resolved values, identical across rankers
    std::vector<std::string> unknownObjectives;
    std::size_t sweepWins = 0;
    double sweepMeanRank = 0.0;
};
struct SelectionReport {
    RankerKind ranker = RankerKind::Pareto;
    UnknownPolicy policy = UnknownPolicy::Incomparable;
    std::vector<SelectedCandidate> order;
    ConflictDiagnostic diagnostic;
    std::size_t sweepVectors = 0;
    RankingResult pareto;  // the full rankCandidates result the selection started from
};
// Validates like rankCandidates, plus: all-zero weights for chebyshev, sweep steps 0 or more than kMaxSweepVectors
// vectors -> ranking.bad_options. Always carries the diagnostic.
Result<SelectionReport> selectCandidates(const std::vector<RankCandidate>& candidates, const SelectionOptions& o);
std::string selectionJson(const SelectionReport& r, const SelectionOptions& o);

// MG-1551: a pair whose order reversed between two complete orders of the same candidate ids. Positions are 1-based.
struct RankReversal {
    std::string a, b;  // a was before b in the previous order and is after b in the current one
    int previousA = 0, previousB = 0, currentA = 0, currentB = 0;
};
// Strict swaps only (a ranker order is total). Ids missing from either order are skipped. Sorted by previousA, previousB.
std::vector<RankReversal> rankReversals(const std::vector<std::string>& previousOrder, const std::vector<std::string>& currentOrder);

}  // namespace mg::analysis
