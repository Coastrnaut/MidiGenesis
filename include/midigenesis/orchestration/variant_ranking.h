#pragma once
// Variant ranking (MG-506). Contract: specs/506-mg-506-variant-ranking/contracts/variant-ranking.md.
// Orders stored candidates (MG-363) of one task by the criteria the person chooses: symbolic metric objectives (MG-274
// objective scale 0..1: more / less / target band, each with a weight), the person's own pairwise choices (MG-504,
// Bradley-Terry strength turned into the probability of being preferred over an average candidate of the task, with
// its sufficiency label) and optional diversity (maximal marginal relevance: each next position maximizes
// (1 - diversity) x relevance - diversity x the highest melodic-rhythmic fingerprint similarity (MG-270) to a candidate
// already placed). Relevance is the weighted mean of the KNOWN criterion values; unknown values are never counted as
// zero: every row lists its unknown criteria and the share of weight that was known, and the person may place
// candidates with unknown criteria after all fully known ones. Every row carries a plain explanation of the numbers
// that placed it; identical inputs give an identical ranking, explanation and inputs hash (also after reopening).
// Ranking writes nothing, approves nothing and promotes nothing. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/ranking.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kVariantRankingSchema = "mg.variant.ranking/1";
inline constexpr std::size_t kMaxRankedVariants = 64;
inline constexpr const char* kVariantRankingNote =
    "This order follows only the criteria you chose and approves nothing. Metric values are measurements, not musical "
    "quality; preference values are your own recorded choices.";

struct MetricCriterion {
    std::string metric;  // a registered symbolic metric
    analysis::ObjectiveSense sense = analysis::ObjectiveSense::More;
    double weight = 1.0;            // > 0
    double low = 0.0, high = 1.0;   // Target only: 0 <= low <= high <= 1
};

enum class UnknownPlacement { KnownCriteriaOnly, UnknownLast };
std::string_view unknownPlacementName(UnknownPlacement p);  // known_criteria_only | unknown_last

struct RankingCriteria {
    std::vector<MetricCriterion> metrics;
    double preferenceWeight = 0.0;  // 0 = your choices are not used
    double diversity = 0.0;         // 0..1, 0 = no diversity term
    UnknownPlacement unknowns = UnknownPlacement::KnownCriteriaOnly;
};

struct CriterionValue {
    std::string name;  // "metric:<id> (<sense>)" | "your choices"
    double weight = 0.0;
    std::optional<double> value;  // 0..1 on the common scale; nullopt = unknown
    std::optional<double> raw;    // the metric's normalized value, or the Bradley-Terry strength
    std::string note;             // why unknown, or what the value means
};

struct RankedVariant {
    std::size_t position = 0;  // 1-based
    std::string candidate;     // record hash
    std::vector<CriterionValue> criteria;
    std::vector<std::string> unknown;  // names of unknown criteria
    double knownWeightShare = 0.0;
    std::optional<double> relevance;   // nullopt when no criterion is known
    std::optional<double> similarity;  // highest similarity to an earlier position (diversity on)
    std::size_t similarTo = 0;         // that earlier position (0 = none)
    double diversityPenalty = 0.0;
    std::optional<double> selectionValue;
    std::string explanation;
};

struct VariantRanking {
    std::vector<RankedVariant> order;
    RankingCriteria criteria;
    std::string preferenceSufficiency;  // none | insufficient | sufficient | "" when not used
    std::string preferenceLabel;        // data label of the fit
    std::size_t preferenceChoices = 0;
    std::vector<std::string> preferenceRecords;  // event ids of the choices used
    std::string inputsHash;  // SHA-256 of the canonical inputs (candidates, criteria, choices used, metric schema)
    std::string note;
    Json toJson() const;
    std::string text() const;
};

// Errors: orch.rank.count (0 or more than 64), orch.rank.duplicate, orch.rank.task (candidates of different tasks),
// orch.rank.criteria (no metric criterion and no preference weight), orch.rank.metric (not a registered symbolic metric),
// orch.rank.weight (weight <= 0 or not finite, preference weight < 0, diversity outside 0..1, bad target band), cand.*,
// orch.preference.record, ws.*. Writes nothing.
Result<VariantRanking> rankVariants(ws::WorkspaceService& song, const std::vector<std::string>& candidates, const RankingCriteria& criteria);
// Every candidate of the task, storage order as the tie-break.
Result<VariantRanking> rankTaskVariants(ws::WorkspaceService& song, const ws::TaskId& task, const RankingCriteria& criteria);

}  // namespace mg::orch
