#pragma once
// MG-274 multiobjective ranking. Candidates (id + metric values) are ranked by Pareto non-dominated fronts over
// chosen objectives on a common 0..1 scale (more / less / target band; higher = closer to the stated preference,
// never "better music"), with an explicit unknown policy, crowding distance (Deb et al. 2002, register S111), a
// preference-aware score applied only inside a front, and a diversity archive. Unknown values are never scored
// as 0 by default. Existing scoring (compositeScore, weight profiles) is unchanged. Qt-free, deterministic.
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

struct RankingResult {
    std::vector<RankedCandidate> ranked;           // rank order
    std::vector<std::vector<std::size_t>> fronts;  // input indices per front, ascending
    std::vector<std::size_t> archive;              // input indices, rank order
    UnknownPolicy policy = UnknownPolicy::Incomparable;
    std::string note;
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

std::string rankingJson(const RankingResult& r, const RankingOptions& o);

}  // namespace mg::analysis
