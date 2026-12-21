// MG-1330: batch route decision (see batch_route.h).
#include "midigenesis/ai/batch_route.h"

#include <cstdint>
#include <utility>

namespace mg::ai {

namespace {
BatchRouteDecision refuse(const char* code, std::string message, bool capChecked) {
    BatchRouteDecision d;
    d.code = code;
    d.message = std::move(message) + "; nothing was sent and no other route was chosen";
    d.capChecked = capChecked;
    return d;
}
}  // namespace

BatchRouteDecision decideBatchRoute(const BatchRouteInput& in) {
    if (!in.optedIn) return refuse(kBatchNotOptedInCode, "the batch route needs the person's opt-in for this work", false);
    if (!in.consentRecorded) return refuse(kBatchConsentMissingCode, "the batch route needs recorded cloud consent", false);
    const BudgetLimits& l = in.limits;
    const BudgetTotals& s = in.spent;
    const PreflightEstimate& e = in.estimate;
    const std::int64_t input = s.inputTokens + e.inputTokens;
    const std::int64_t output = s.outputTokens + e.outputTokens;
    auto over = [](const char* dim) { return refuse(kBatchOverCapCode, std::string("the request would exceed the ") + dim + " cap", true); };
    if (l.maxRequests > 0 && s.requestsSent + 1 > l.maxRequests) return over("requests");
    if (l.maxInputTokens > 0 && input > l.maxInputTokens) return over("input_tokens");
    if (l.maxOutputTokens > 0 && output > l.maxOutputTokens) return over("output_tokens");
    if (l.maxTotalTokens > 0 && input + output > l.maxTotalTokens) return over("total_tokens");
    if (l.maxCost > 0) {
        if (!e.cost.known || s.unknownCostAttempts > 0)
            return refuse(kBatchCapUncheckedCode, "the cost cap cannot be checked without a known cost", false);
        if (s.knownCost + e.cost.amount > l.maxCost) return over("cost");
    }
    BatchRouteDecision d;
    d.allowed = true;
    d.capChecked = true;
    return d;
}

}  // namespace mg::ai
