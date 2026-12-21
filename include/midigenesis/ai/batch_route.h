#pragma once
// MG-1330 (CAP-0044, AC-1): the batch route decision. A request goes on the batch route only when the person opted in to
// batch for this work, cloud consent is recorded and the cap check passed: the spent totals plus the request's preflight
// estimate (one request, its estimated input, its maximum output, their sum and its estimated cost) against every
// non-zero limit. A cost cap whose cost cannot be estimated refuses (the check is never skipped). The decision sends
// nothing and never picks another route on refusal. Pure C++20, Qt-free.
#include <string>

#include "midigenesis/ai/budget.h"

namespace mg::ai {

inline constexpr const char* kBatchNotOptedInCode = "batch.not_opted_in";
inline constexpr const char* kBatchConsentMissingCode = "batch.consent_missing";
inline constexpr const char* kBatchOverCapCode = "batch.over_cap";
inline constexpr const char* kBatchCapUncheckedCode = "batch.cap_unchecked";

struct BatchRouteInput {
    bool optedIn = false;
    bool consentRecorded = false;
    BudgetLimits limits;
    BudgetTotals spent;
    PreflightEstimate estimate;
};

struct BatchRouteDecision {
    bool allowed = false;
    std::string code;     // "" when allowed
    std::string message;
    bool capChecked = false;  // the cap check ran (and passed when allowed)
};

BatchRouteDecision decideBatchRoute(const BatchRouteInput& in);

}  // namespace mg::ai
