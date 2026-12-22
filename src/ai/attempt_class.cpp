// MG-2984: attempt response class (see attempt_class.h). Reads `text`, `toolCalls`, the stop reason, the identity fields and the
// failure of a response; `contentBlocks` (hidden reasoning) is never read.
#include "midigenesis/ai/attempt_class.h"

namespace mg::ai {

namespace {

// At most `max` bytes, never cutting a UTF-8 sequence in two.
std::string clip(std::string_view s, std::size_t max) {
    if (s.size() <= max) return std::string(s);
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return std::string(s.substr(0, n));
}

}  // namespace

std::string_view attemptClassName(AttemptClass c) {
    switch (c) {
        case AttemptClass::Answered: return "answered";
        case AttemptClass::Truncated: return "truncated";
        case AttemptClass::ContextExhausted: return "context_exhausted";
        case AttemptClass::Refusal: return "refusal";
        case AttemptClass::Empty: return "empty";
        case AttemptClass::Failed: return "failed";
    }
    return "failed";
}

AttemptResponseClass classifyAttemptResponse(const StructuredResponse& r, std::string_view requestedModel, std::int64_t elapsedMs) {
    AttemptResponseClass c;
    const bool refusal = r.stopReason == StopReason::Refusal || r.failure.kind == FailureKind::Refusal;
    const bool context = r.stopReason == StopReason::ContextWindowExceeded || r.failure.kind == FailureKind::ContextExhausted;
    if (!r.ok && !refusal && !context) c.cls = AttemptClass::Failed;
    else if (refusal) c.cls = AttemptClass::Refusal;
    else if (context) c.cls = AttemptClass::ContextExhausted;
    else if (r.stopReason == StopReason::MaxTokens) c.cls = AttemptClass::Truncated;
    else if (r.text.empty() && r.toolCalls.empty()) c.cls = AttemptClass::Empty;
    else c.cls = AttemptClass::Answered;

    c.servedModel = r.model.empty() ? std::string("unreported") : clip(r.model, kAttemptModelMaxBytes);
    c.requestedModel = clip(requestedModel, kAttemptModelMaxBytes);
    c.mock = r.isMock || r.providerKind == ProviderKind::Mock;
    c.runtimeKind = c.mock ? std::string("mock") : providerKindName(r.providerKind);
    c.providerName = clip(r.providerName, kAttemptShortMaxBytes);
    c.elapsedMs = elapsedMs < 0 ? -1 : elapsedMs;
    c.visibleBytes = static_cast<std::int64_t>(r.text.size());
    c.toolCalls = static_cast<std::int64_t>(r.toolCalls.size());
    c.stopReasonRaw = clip(r.stopReasonRaw, kAttemptShortMaxBytes);
    if (c.cls == AttemptClass::Failed) {
        c.failureKind = failureKindName(r.failure.kind);
        c.failureCode = clip(r.failure.code, kAttemptShortMaxBytes);
    }
    return c;
}

Json attemptResponseClassToJson(const AttemptResponseClass& c) {
    Json runtime = Json::object();
    runtime["kind"] = c.runtimeKind;
    runtime["mock"] = c.mock;
    runtime["provider"] = c.providerName;
    runtime["elapsed_ms"] = c.elapsedMs;
    Json j = Json::object();
    j["class"] = std::string(attemptClassName(c.cls));
    j["served_model"] = c.servedModel;
    j["requested_model"] = c.requestedModel;
    j["runtime"] = runtime;
    j["visible_bytes"] = c.visibleBytes;
    j["tool_calls"] = c.toolCalls;
    j["stop_reason_raw"] = c.stopReasonRaw;
    j["failure_kind"] = c.failureKind;
    j["failure_code"] = c.failureCode;
    return j;
}

}  // namespace mg::ai
