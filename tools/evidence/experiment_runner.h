// The decisions of experiment.run() (scripts/experiments/review/experiment.py), served by `mg_evidence review-serve`
// as the "runner.*" ops (MG-3697, contract: specs/3697-mg-3697-experiment-runner-loop-cpp/contracts/review-serve-runner.md).
#pragma once

#include "midigenesis/core/json.h"

#include <string>

namespace mgevidence {

// The reply to one runner op as a JSON object: {"session":ID,"text":ACTIONS} for runner.begin, {"text":ACTIONS} for
// runner.step, {"ok":true} for runner.end, or {"error":REASON,"kind":"value"}. ACTIONS is a JSON list in order.
mg::Json runnerAnswer(const std::string& op, const mg::JsonObject& request);

}  // namespace mgevidence
