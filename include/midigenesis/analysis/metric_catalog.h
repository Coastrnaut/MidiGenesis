#pragma once
// MG-275 metric catalog target. Counts unique registered metric IDs and distinct metrics after deduplication
// (high-overlap partners merged into one cluster), audits per-metric field coverage (formula, units, bounds,
// direction, confidence rule, unknown rule, source, fixture) and enforces the round-2 target of at least 100
// distinct meaningful metrics. Metric values are estimates of measurable properties, never claims of quality.
// Qt-free.
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

inline constexpr std::size_t kMetricCatalogTarget = 100;

struct MetricCatalogSummary {
    std::size_t registered = 0;      // registry entries
    std::size_t uniqueIds = 0;       // unique IDs
    std::size_t distinctAfterDedup = 0;  // clusters after merging high-overlap partners
    std::vector<std::vector<std::string>> mergedClusters;  // clusters with more than one id, registry order
    std::map<std::string, std::size_t> perFamily;
    std::map<std::string, std::size_t> perKind;  // "descriptor", "conformance"
    std::size_t baseline = 0;
    std::vector<std::string> incomplete;  // "id: missing field" entries (empty when every field is present and valid)
    bool meetsTarget = false;             // distinctAfterDedup >= kMetricCatalogTarget and incomplete empty
};

MetricCatalogSummary metricCatalogSummary();
// Same audit over an arbitrary spec list (used by negative tests).
MetricCatalogSummary summarizeCatalog(const std::vector<MetricSpec>& specs);

}  // namespace mg::analysis
