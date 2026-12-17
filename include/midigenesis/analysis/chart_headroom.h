#pragma once
// MG-3642: per-title headroom report under the current guards (specs/3642-mg-3642-title-headroom-report/).
// Read-only, Qt-free and deterministic: no file, network or provider access; nothing is written or rescored.

#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

// The analyze pipeline's metric part, shared by chart analyze and the headroom report (one copy, so the report's term
// values are exactly chart analyze's).
// The analysis-only lane class of the named weight profile (MG-3636).
void laneClasses(Composition& score, const std::string& weights);
// Read MG Chart text into a score with the lane classes applied; the chart analyze input caps and refusals apply.
Result<Composition> chartScore(std::string_view text, Dialect dialect, const std::string& weights);
struct ChartTerms {
    std::vector<analysis::MetricResult> metrics;  // after v1's unknown rules
    Json keyEstimate;
    Json leads;
};
// Key (declared or estimated, or inheritedKey for a slice of a song whose key is already in score.key), computeMetrics,
// lead isolation and v1's unknown rules.
ChartTerms chartTerms(Composition& score, Dialect dialect, const std::string& leadLane, const Json* inheritedKey = nullptr);

// The report (mg.chart.headroom/1). input: original, current (MG Chart text), dialect, weights, optional lead_lane, and
// witnesses [{id, source, verdict?}] (at most 32). Refusals are chart.headroom.* or the chart analysis codes.
Result<Json> headroomReport(const Json& input);
Json headroomInputSchema();
Json headroomOutputSchema();

}  // namespace mg::chart
