#pragma once

#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"

namespace mg::chart {

// One lane, in time order with a single highest note at each onset.
Json leadObservation(const std::vector<Note>& line);

// Analyze a supplied chart in memory. The optional references are inline charts, never paths.
Result<Json> analyzeChart(std::string_view source, Dialect dialect, const Json& options);
Json analysisOutputSchema();

}  // namespace mg::chart
