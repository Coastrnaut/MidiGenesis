#pragma once
// Owner preference loop, part 2 (MG-2601, extends MG-632). Contract:
// specs/2601-mg-2601-extends-mg-632-owner-preference-loop/contracts/taste-loop.md.
// (1) Takes bound to order positions: every take (variant) of a listening package is paired with one position of a
// factory order file (schema mg.factory.order/1); the bound ranking carries each take's declared position, run and cell
// next to its MG-632 values and its uncertainty interval (strength -/+ 1.96 standard errors).
// (2) A learned taste model: a ridge regression (penalty 1.0, standardized features, unpenalized intercept) of the
// MG-632 strengths of the compared takes on their feature vectors, applied to new, unrated candidates with a 95%
// prediction interval. Predictions are labelled with the provenance of the ratings they come from and never count as
// owner listening. Pure functions: no files, no network, no Qt.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/preference_loop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::pref {

inline constexpr const char* kBoundRankSchema = "mg.listening.bound_rank/1";
inline constexpr const char* kTastePredictionsSchema = "mg.taste.predictions/1";
inline constexpr const char* kFactoryOrderSchema = "mg.factory.order/1";
inline constexpr double kTasteRidge = 1.0;

struct OrderPosition {
    int position = 0;  // >= 1, unique within the order
    std::string run;   // non-empty
    int cell = 0;      // >= 0
};
struct TakeBinding {
    std::string take;  // a package variant id
    int position = 0;  // an OrderPosition::position (never a list index)
};

// Errors: pref.bind.order (wrong schema, missing or invalid field, duplicate position).
Result<std::vector<OrderPosition>> parseOrderPositions(const Json& order);
// A JSON array of {take, position}. Errors: pref.bind.take (malformed entry).
Result<std::vector<TakeBinding>> takeBindingsFromJson(const Json& bindings);

struct BoundEntry {
    VariantWeight weight;  // the MG-632 values, unchanged
    int orderPosition = 0;
    std::string run;
    int cell = 0;
    std::optional<double> low, high;  // strength -/+ 1.96 SE; absent when not compared
};
struct BoundRanking {
    std::string packageId, provenance;
    bool ownerListening = false, synthetic = false;
    std::vector<BoundEntry> entries;  // MG-632 ranking order
    std::vector<int> unboundPositions;
};
// Errors: pref.bind.take (ranking of another package, unknown take, take bound twice, take without a binding),
// pref.bind.position (position not in the order, position used twice).
Result<BoundRanking> bindRanking(const LoopPackage& package, const LoopResult& ranking,
                                 const std::vector<OrderPosition>& order, const std::vector<TakeBinding>& bindings);
Json boundRankingJson(const BoundRanking& b);

struct FeatureRow {
    std::string id;
    std::map<std::string, double> values;
};
struct TasteModel {
    std::vector<std::string> features;  // sorted names
    std::vector<double> means, spreads, weights;  // per feature, on standardized features
    double intercept = 0.0;
    double residualSpread = 0.0;
    std::vector<std::vector<double>> inverse;  // (X'X + P)^-1, intercept first
    std::size_t takesUsed = 0;
    std::string provenance;
};
// Errors: pref.taste.features (a compared take without a row, duplicate row, names differ, non-finite value, zero
// spread), pref.taste.insufficient (MG-632 fit not sufficient, fewer than features + 2 compared takes).
Result<TasteModel> learnTaste(const LoopResult& ranking, const std::vector<FeatureRow>& rows);

struct TastePrediction {
    std::string id;
    double strength = 0.0, low = 0.0, high = 0.0;
    double preferredOverAverage = 0.0;
};
struct TastePredictions {
    std::string provenance;
    std::string label;  // "predicted from <provenance> ratings, not listening"
    TasteModel model;
    std::vector<TastePrediction> predictions;  // strength desc, then id
};
// Errors: pref.taste.features (duplicate candidate, names differ, non-finite value).
Result<TastePredictions> predictTaste(const TasteModel& model, const std::vector<FeatureRow>& candidates);
Json tastePredictionsJson(const TastePredictions& p);
std::string tastePredictionsText(const TastePredictions& p);

}  // namespace mg::pref
