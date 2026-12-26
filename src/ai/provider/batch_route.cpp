// MG-1330: batch route decision (see batch_route.h).
#include "midigenesis/ai/batch_route.h"

#include <cstdint>
#include <utility>

namespace mg::ai {

namespace {
BatchRouteDecision refusedText(const char* code, std::string message, bool capChecked) {  // the text already says that nothing was sent
    BatchRouteDecision d;
    d.code = code;
    d.message = std::move(message);
    d.capChecked = capChecked;
    return d;
}
BatchRouteDecision refuse(const char* code, std::string message, bool capChecked) {
    return refusedText(code, std::move(message) + "; nothing was sent and no other route was chosen", capChecked);
}
}  // namespace

BatchRouteDecision decideBatchRoute(const BatchRouteInput& in) {
    if (!in.optedIn) return refuse(kBatchNotOptedInCode, "the batch route needs the person's opt-in for this work", false);
    if (!in.consentRecorded) return refuse(kBatchConsentMissingCode, "the batch route needs recorded cloud consent", false);
    const BudgetLimits& l = in.limits;
    if (!l.unconfirmed.empty()) return refuse(kLimitsUnconfirmedCode, limitsUnconfirmedText(l.unconfirmed), false);  // MG-4379
    const BudgetTotals& s = in.spent;
    const PreflightEstimate& e = in.estimate;
    const std::int64_t input = s.inputTokens + e.inputTokens;
    const std::int64_t output = s.outputTokens + e.outputTokens;
    const auto said = [&in, &l, &e](const OverCapRequest& at) {  // MG-4735: the studio's sentence, where the limits name their page
        return limitReachedText(l, at, in.open.requestsSent > 0 ? kBatchStillOpen : "", e.cost.currency);
    };
    auto over = [&in, &said](const char* dim, OverCapRequest at = {}) {
        if (std::string text = said(at); !text.empty()) return refusedText(kBatchOverCapCode, std::move(text), true);
        return refuse(kBatchOverCapCode, std::string(in.requests == 1 ? "the request" : "the requests") + " would exceed the " + dim + " cap", true);
    };
    if (l.maxRequests > 0 && s.requestsSent + in.requests > l.maxRequests) return over("requests", {BudgetDimension::Requests, double(l.maxRequests), double(s.requestsSent), double(in.requests), 0, {}});
    if (l.maxInputTokens > 0 && input > l.maxInputTokens) return over("input_tokens", {BudgetDimension::InputTokens});
    if (l.maxOutputTokens > 0 && output > l.maxOutputTokens) return over("output_tokens", {BudgetDimension::OutputTokens});
    if (l.maxTotalTokens > 0 && input + output > l.maxTotalTokens) return over("total_tokens", {BudgetDimension::TotalTokens, double(l.maxTotalTokens), double(s.inputTokens + s.outputTokens),
                                    double(e.inputTokens + e.outputTokens), 0, {}});
    if (l.maxCost > 0) {
        if (!e.cost.known || s.unknownCostAttempts > 0) {
            const char* why = !e.cost.known ? kThisCostUnknown : in.open.unknownCostAttempts > 0 ? kOpenBatchCostUnknown : kEarlierCostUnknown;
            if (std::string text = said({BudgetDimension::Cost, l.maxCost, s.knownCost, 0, 0, why}); !text.empty()) return refusedText(kBatchCapUncheckedCode, std::move(text), false);
            return refuse(kBatchCapUncheckedCode, "the cost cap cannot be checked without a known cost", false);
        }
        if (!in.uncachedAdds.known || in.uncachedBooked.notCounted > 0)
            return refuse(kBatchCapUncheckedCode, "the uncached-equivalent allowance cannot be checked while a request has no known price", false);
        if (s.knownCost + e.cost.amount > l.maxCost) return over("cost", {BudgetDimension::Cost, l.maxCost, s.knownCost, e.cost.amount, 0, {}});
        if (in.uncachedBooked.amount + in.uncachedAdds.amount > l.maxCost) {
            if (!l.costPlace.empty())
                return refusedText(kBatchOverAllowanceCode, "counted as if nothing were cached, " +
                                                                said({BudgetDimension::Cost, l.maxCost, in.uncachedBooked.amount, in.uncachedAdds.amount, 0, {}}), true);
            return refuse(kBatchOverAllowanceCode, "counted as if nothing were cached, the requests would exceed the cost limit", true);
        }
    }
    BatchRouteDecision d;
    d.allowed = true;
    d.capChecked = true;
    return d;
}

}  // namespace mg::ai
