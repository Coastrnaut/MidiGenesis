// The pure helpers of the review modules chart_review.py, catalog_review.py, morph.py and deliver_review.py (MG-3699,
// slice 4 of the experiment-script thinning), served by `mg_evidence review-serve` as the "review.*" ops
// (contract: specs/3699-mg-3699-review-modules-thinning/contracts/review-serve-review.md).
#pragma once

#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence {

// The reply to one review op: {"text": JSON in the old helper's key order}, {"raises": "ValueError"|"TypeError"|
// "ZeroDivisionError", "message"} or {"raises": "KeyError", "key"} for what the old helper raised, or
// {"error", "kind": "value"}.
mg::Json reviewAnswer(const std::string& op, const mg::JsonObject& request);

}  // namespace mgevidence
