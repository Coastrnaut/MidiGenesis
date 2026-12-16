#pragma once
#include "midigenesis/core/json.h"

namespace mg::chart {
// Serialize supplied section-relative events, with no strategy call or workspace write.
Result<Json> morphChart(const Json& request);
Result<Json> writeChart(const Json& request);
// Extract a complete lane take with a digest of the reviewed source and scope.
Result<Json> extractChart(const Json& request);
}  // namespace mg::chart
