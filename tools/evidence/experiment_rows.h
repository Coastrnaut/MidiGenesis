// The pure row helpers of scripts/experiments/review/experiment.py (MG-3696), served by `mg_evidence review-serve`
// as the "rows.*" ops (contract: specs/3696-mg-3696-experiment-script-thinning/contracts/review-serve-rows.md).
#pragma once

#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence {

// The reply to one rows op: {"text": JSON in the old helper's key order}, {"raises": "ValueError"|"TypeError",
// "message"} or {"raises": "KeyError", "key"} for what the old helper raised, or {"error", "kind": "value"}.
mg::Json rowsAnswer(const std::string& op, const mg::JsonObject& request);

}  // namespace mgevidence
