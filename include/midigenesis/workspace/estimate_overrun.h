#pragma once
// MG-1375 (CAP-0089 AC-3): how often and by how much reported usage passed the preflight estimate (the reservation) of a
// budget session's attempts, for input and output tokens apart. Comparable attempts: dispatched, settled completed or
// failed after sending, with usage reported. Overrun size: reported minus reserved tokens, when above 0 (reserved input
// includes the retained context the reservation carried, MG-2529). Median and 95th percentile by nearest rank
// (ceil(p x n)). Contract: specs/1375-mg-1375-privacy-provider-spend-ledger-system-guard/contracts/spend-guards.md.
// Part of mg_core: no Qt, no network, read-only.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

struct OverrunStats {
    int comparable = 0;
    int overruns = 0;
    std::vector<std::int64_t> sizes;  // ascending
    std::int64_t largest = 0, median = 0, p95 = 0;  // 0 when there are no overruns
    double meanSize = 0;
};

struct OverrunReport {
    std::string sessionLabel;
    OverrunStats input, output;
    int notComparable = 0;
};

// MG-4017: one call against its estimate, in tokens. The input estimate includes the retained context.
struct CallEstimate {
    std::int64_t inputEstimate = 0, inputUsed = 0;
    std::int64_t outputEstimate = 0, outputUsed = 0;
};
// None when the call can't be compared. estimateOverruns uses the same rule.
std::optional<CallEstimate> callEstimate(const ProviderAttemptRecord& a);
// "input: 1300 instead of 1000 tokens (300 more, 30%)", "no" within the estimate, "not known" without a comparison.
std::string callEstimateText(const std::optional<CallEstimate>& c);

inline constexpr const char* kOverrunSchema = "mg.budget.overruns/1";

// Pure: the report of the given attempts.
OverrunReport estimateOverruns(const std::vector<ProviderAttemptRecord>& attempts);
// The report of one session from the ledger (reads only). Errors: ws.budget.no_session, ws.store.*.
Result<OverrunReport> estimateOverruns(ProviderBudgetLedger& ledger, std::string_view sessionLabel);
// JSON mg.budget.overruns/1 (data-model.md): empty sizes give null largest, median, p95 and mean and frequency percent null.
Json overrunReportJson(const OverrunReport& r);
// MG-4017: the same figures as sentences for a person; without a comparable call it says so and gives no percentage.
std::string overrunText(const OverrunReport& r);

}  // namespace mg::ws
