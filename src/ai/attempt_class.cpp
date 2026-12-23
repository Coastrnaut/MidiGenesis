// MG-2984: attempt response class (see include/midigenesis/ai/attempt_class.h).
#include "midigenesis/ai/attempt_class.h"

namespace mg::ai {
namespace {

// At most maxBytes bytes, cut back to a UTF-8 lead byte so no code point is split.
std::string clipBytes(std::string_view s, std::size_t maxBytes) {
    if (s.size() <= maxBytes) return std::string(s);
    std::size_t n = maxBytes;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return std::string(s.substr(0, n));
}

AttemptClass decide(const StructuredResponse& r) {
    const FailureKind fk = r.failure.kind;
    const bool refusal = r.stopReason == StopReason::Refusal || fk == FailureKind::Refusal;
    const bool context = r.stopReason == StopReason::ContextWindowExceeded || fk == FailureKind::ContextExhausted;
    // Fail closed: a not-ok response is failed unless its failure names a refusal or the context window.
    if (!r.ok && fk != FailureKind::Refusal && fk != FailureKind::ContextExhausted) return AttemptClass::Failed;
    if (refusal) return AttemptClass::Refusal;
    if (context) return AttemptClass::ContextExhausted;
    if (r.stopReason == StopReason::MaxTokens) return AttemptClass::Truncated;
    if (r.text.empty() && r.toolCalls.empty()) return AttemptClass::Empty;
    return AttemptClass::Answered;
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

AttemptResponseClass classifyAttemptResponse(const StructuredResponse& r, std::string_view requestedModel,
                                             std::int64_t elapsedMs) {
    AttemptResponseClass c;
    c.cls = decide(r);
    c.servedModel = r.model.empty() ? std::string("unreported") : clipBytes(r.model, kAttemptModelMaxBytes);
    c.requestedModel = clipBytes(requestedModel, kAttemptModelMaxBytes);
    c.mock = r.isMock || r.providerKind == ProviderKind::Mock;
    c.runtimeKind = c.mock ? std::string("mock") : providerKindName(r.providerKind);
    c.provider = clipBytes(r.providerName, kAttemptProviderMaxBytes);
    c.elapsedMs = elapsedMs < 0 ? -1 : elapsedMs;
    c.visibleBytes = static_cast<std::int64_t>(r.text.size());  // contentBlocks are never read
    c.toolCalls = static_cast<std::int64_t>(r.toolCalls.size());
    c.stopReasonRaw = clipBytes(r.stopReasonRaw, kAttemptStopReasonMaxBytes);
    if (c.cls == AttemptClass::Failed) {
        c.failureKind = failureKindName(r.failure.kind);
        if (c.failureKind.empty()) c.failureKind = "none";
        c.failureCode = clipBytes(r.failure.code, kAttemptFailureCodeMaxBytes);
    }
    return c;
}

Json attemptResponseClassToJson(const AttemptResponseClass& c) {
    Json j = Json::object();
    j["class"] = std::string(attemptClassName(c.cls));
    j["served_model"] = c.servedModel;
    j["requested_model"] = c.requestedModel;
    Json rt = Json::object();
    rt["kind"] = c.runtimeKind;
    rt["mock"] = c.mock;
    rt["provider"] = c.provider;
    rt["elapsed_ms"] = c.elapsedMs;
    j["runtime"] = rt;
    j["visible_bytes"] = c.visibleBytes;
    j["tool_calls"] = c.toolCalls;
    j["stop_reason_raw"] = c.stopReasonRaw;
    j["failure_kind"] = c.failureKind;
    j["failure_code"] = c.failureCode;
    return j;
}

}  // namespace mg::ai
