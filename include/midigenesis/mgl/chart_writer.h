#pragma once
#include "midigenesis/core/json.h"

#include <string>
#include <string_view>
#include <vector>

namespace mg::chart {
// Serialize supplied section-relative events, with no strategy call or workspace write.
Result<Json> morphChart(const Json& request);
Result<Json> writeChart(const Json& request);
// MG-4141: the same, for an edit (chart-write, chart-morph, MCP chart.write and chart.morph). An edit that adds and
// removes no note returns the parent's text (source, source_sha256, receipt and trace name the parent's bytes) with
// unchanged: true; another edit of a parent carries register_overlaps when it is not empty. replaceChart and the no-LLM
// generator keep writeChart.
Result<Json> morphChartEdit(const Json& request);
Result<Json> writeChartEdit(const Json& request);
// MG-3752: the bars (1-based, by onset) where an edit makes LANE's pitch range share a pitch with another pitched lane's
// range in the same bar and the parent did not: [{lane, with, bars}]. Drum lanes are never compared.
Json registerOverlaps(const std::string& before, const std::string& after, const std::string& dialectName, const std::string& lane);
// Extract a complete lane take with a digest of the reviewed source and scope.
Result<Json> extractChart(const Json& request);
// MG-3644: write the full notes of whole lanes (absolute ticks) or of single sections in one operation
// (mg.chart.replace/1); one overlap check on the final notes, every changed section written through writeChart.
Result<Json> replaceChart(const Json& request);
// MG-3765: the 1-based section number a selector names. Forms: NAME (a whole section name), KIND[N] (the N-th section of
// that kind, from 1) and KIND[last]; letter case is ignored. A section's kind is its name in lower case up to the first
// space or digit ("Refrain 3" -> refrain). Refusal: chart.extract.section, naming the selector and the chart's sections.
Result<int> resolveSection(const std::vector<std::string>& names, std::string_view selector);
}  // namespace mg::chart
