#pragma once
#include "midigenesis/core/json.h"

namespace mg::chart {
// Serialize supplied section-relative events, with no strategy call or workspace write.
Result<Json> writeChart(const Json& request);
}  // namespace mg::chart
