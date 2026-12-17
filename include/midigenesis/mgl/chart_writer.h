#pragma once
#include "midigenesis/core/json.h"

namespace mg::chart {
// Serialize supplied section-relative events, with no strategy call or workspace write.
Result<Json> morphChart(const Json& request);
Result<Json> writeChart(const Json& request);
// Extract a complete lane take with a digest of the reviewed source and scope.
Result<Json> extractChart(const Json& request);
// MG-3644: write the full notes of whole lanes (absolute ticks) or of single sections in one operation
// (mg.chart.replace/1); one overlap check on the final notes, every changed section written through writeChart.
Result<Json> replaceChart(const Json& request);
}  // namespace mg::chart
