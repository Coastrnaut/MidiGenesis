// The validity card fold (MG-912, Round 7 G2): evidence.py validity write / check / summary-check (MG-807) in C++.
// The E41, E43 and E44 results are folded into card-results files under results/validity/, the metric cards are
// rendered by the shipped studio (`studio metrics card`) and the validity summary is written; check follows the
// citation chain link by link and compares a fresh rendering byte for byte.
#pragma once

#include "files.h"
#include "midigenesis/core/json.h"

namespace mgevidence {

inline constexpr const char* kValiditySchema = "mg.r6.validity/1";
inline constexpr const char* kValidityIndexSchema = "mg.r6.validity_index/1";
inline constexpr const char* kCardResultsSchema = "midigenesis.r6.metric_card_results.v1";
inline constexpr const char* kMetricCardsDir = "docs/lab/engineering/rounds/round6/metric-cards";
inline constexpr const char* kValiditySummaryFile = "docs/lab/engineering/rounds/round6/validity-summary.md";

mg::Json validityFold(const fs::path& root, const fs::path& studio);
mg::Json validityCheck(const fs::path& root, const fs::path& studio);
mg::Json validitySummaryCheck(const fs::path& root);
mg::Json foldSide(const std::string& eid, const mg::Json& res, const mg::Json& side);  // {metric: row}; throws PyError

// A Python exception the fold would raise (type name and str()), reported as "<side> malformed (<type>: <text>)".
struct PyError {
    std::string type;
    std::string text;
};

}  // namespace mgevidence
