#pragma once
// MG-1372: a session's output-token measure when some sent calls reported no usage, compared with an independent
// usage figure, and the record check that catches a bound reported as the actual count.
// Contract: specs/1372-mg-1372-privacy-provider-song-workspace-system-measure/contracts/usage-measure.md.
// Part of mg_core: no Qt, no network; it reads and sends nothing.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/coordinator.h"

namespace mg::orch {

struct UsageMeasure {
    std::int64_t reportedOutputTokens = 0;  // sum of reported output tokens
    std::int64_t outputTokensBound = 0;     // reported sum plus the sent limits of unreported calls
    int unreportedCalls = 0;
};
UsageMeasure usageMeasureOf(const SessionUsage& u);

// An independent output-token figure (for example the provider's own usage page) and a label naming its source.
struct IndependentUsage {
    std::optional<std::int64_t> outputTokens;
    std::string source;  // 1..64 bytes of letters, digits, spaces and ".-_"
};

struct UsageComparison {
    std::string verdict;  // "agrees" | "above_bound" | "below_reported" | "not_available"
    UsageMeasure measure;
    std::optional<std::int64_t> independent;
    std::string source;
};
// not_available when the figure is missing or negative or the label is not valid; below_reported when the figure is
// below the reported sum; above_bound when above the bound; else agrees (both ends inclusive).
UsageComparison compareUsage(const UsageMeasure& m, const IndependentUsage& i);
Json usageComparisonJson(const UsageComparison& c);

// Problems in a stored `usage` object: "bound_as_actual" when unreported_calls > 0 and output_tokens_observed is a
// number or output_tokens >= output_tokens_bound; "bound_below_reported" when output_tokens_bound < output_tokens. A
// record without the added keys (written before MG-1372) has no problem.
std::vector<std::string> usageMeasureProblems(const Json& usage);

}  // namespace mg::orch
