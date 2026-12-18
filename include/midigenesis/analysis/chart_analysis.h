#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"

namespace mg::analysis {
struct MetricResult;
struct WeightProfile;
}  // namespace mg::analysis

namespace mg::chart {

// One lane, in time order with a single highest note at each onset.
Json leadObservation(const std::vector<Note>& line);

// Analyze a supplied chart in memory. The optional references are inline charts, never paths.
// MG-3637: options.original (MG Chart text, same dialect) adds the chart_v2 block beside the unchanged v1 report.
Result<Json> analyzeChart(std::string_view source, Dialect dialect, const Json& options);
// MG-3706: the same report for reporting only (`studio chart analyze`): a built range profile is scored even without
// MG-3707's gate record. analyzeChart, which every optimisation path uses, refuses it (range.not_gated).
Result<Json> analyzeChartReport(std::string_view source, Dialect dialect, const Json& options);
Json analysisOutputSchema();

// MG-3637: the frozen CHART v2 definition (specs/3637-mg-3637-chart-v2-beside-v1/contracts/chart-v2-definition.txt,
// byte for byte with LF line ends) and its SHA-256. Changing either is a new version, never an edit.
const std::string& chartV2Definition();
std::string chartV2DefinitionSha256();
// MG-3637: the chart_v2 block. Track i of both scores is the lane codes[i]; lane classes are already applied. v1 holds the
// candidate's v1 metrics after v1's unknown rules; profile is the v1 profile. Pure computation, no I/O.
Json chartV2(const Composition& candidate, const Composition& original, const std::vector<std::string>& codes,
             const std::vector<analysis::MetricResult>& v1, const analysis::WeightProfile& profile);

}  // namespace mg::chart
