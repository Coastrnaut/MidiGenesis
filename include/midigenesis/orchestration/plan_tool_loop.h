#pragma once
// MG-1953 (AC-4): the plan tool loop. A model writes an MGL plan with one strict, read-only client tool, plan_check,
// which runs the checks of `midigenesis mgl validate` (mgl::checkPlan) and answers one line per diagnostic, worded
// "line <n>: <rule>: <message>" (line 0 when the diagnostic has no line). The loop ends after the turn in which a check
// reported the plan valid and returns that plan; no further provider request is sent. Qt-free, no files, no network.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/ai/toolloop.h"

namespace mg::orch {

inline constexpr const char* kPlanCheckTool = "plan_check";
inline constexpr std::size_t kPlanCheckMaxBytes = 262144;

struct PlanCheckOutcome {
    bool valid = false;
    std::vector<std::string> messages;  // "line <n>: <rule>: <message>", validation order
};

// The checker the tool runs (exposed for tests and callers that check without a loop).
PlanCheckOutcome checkPlanForLoop(const std::string& source);
// The tool definition and handler (strict; input {"source": string}; 1..kPlanCheckMaxBytes bytes, checked by the
// handler because strict schemas carry no length bounds).
ai::ClientTool planCheckClientTool();

struct PlanLoopOptions {
    ai::ToolLoopOptions loop;  // iteration bound and limits; stopAfterTool is set by the plan loop
    bool stopOnValid = true;   // test seam only: false is the planted variant that keeps going after a valid check
};

struct PlanLoopResult {
    bool ok = false;           // a check reported the plan valid
    std::string plan;          // the plan text of that check
    std::vector<PlanCheckOutcome> checks;  // every check run, in order
    ai::ToolLoopResult loop;
};

PlanLoopResult runPlanToolLoop(ai::ModelProvider& provider, ai::StructuredRequest req, const PlanLoopOptions& options = {});

}  // namespace mg::orch
