#pragma once
// MG-1974: a long plan by outline first, then the detail per section (one request per harmony the sections use).
// Spec: specs/1974-mg-1974-mgl-plan-and-diagnostics-system-interact-part-2 (contract contracts/outline-plan.md).
// A separate planning call: the one-shot planner and its requests are unchanged. Every request goes to `record` before
// it is sent (write-ahead); the call stops at the first failure with a named reason and never re-sends, falls back or
// switches provider. Consent, budget and privacy stay with the caller, as for the one-shot planner.
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/llm_song_plan.h"

namespace mg::orch {

inline constexpr const char* kOutlineStopRecordRefused = "record_refused";
inline constexpr const char* kOutlineStopSendFailed = "send_failed";
inline constexpr const char* kOutlineStopOutlineTruncated = "outline_truncated";
inline constexpr const char* kOutlineStopDetailTruncated = "detail_truncated";
inline constexpr const char* kOutlineStopDetailMissing = "detail_missing";
inline constexpr const char* kOutlineStopTooManyHarmonies = "too_many_harmonies";
inline constexpr const char* kOutlineStopPlanRefused = "plan_refused";

struct OutlinePlanOptions {
    PlanPromptOptions prompt;
    int outlineMaxTokens = 4096;
    int detailMaxTokens = 1024;
    std::size_t maxHarmonies = 32;
    std::vector<std::string> artistDenyList;  // MG-4149: the check of the finished plan uses it (PlanCheckOptions)
};
struct OutlinePlanStep {
    std::string kind;     // outline | detail
    std::string harmony;  // detail only
    std::vector<std::string> sections;  // detail only: the sections that use the harmony
    std::string requestDigest;          // llmPlanRequestDigest of the request
    std::string stopReason;             // the provider's stop reason ("max_tokens", "end_turn", ...)
};
struct OutlinePlanResult {
    bool ok = false;
    std::string reason;  // "" when ok, else one of kOutlineStop*
    std::string mgl;     // the assembled plan text
    LlmPlanCheck check;  // the normal plan check of the assembled text (when it got that far)
    std::vector<OutlinePlanStep> steps;
};
// Returns false to stop before the send (write-ahead record failed).
using PlanRequestRecorder = std::function<bool(const ai::StructuredRequest&)>;

OutlinePlanResult planByOutline(const PlanDraft& base, ai::ModelProvider& provider, const std::string& model,
                                const OutlinePlanOptions& options, const PlanRequestRecorder& record = {});

}  // namespace mg::orch
