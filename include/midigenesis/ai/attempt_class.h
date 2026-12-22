#pragma once
// MG-2984 (new capability provider-privacy: attempt.failure-class): the class of one provider response (one attempt), with the
// served model as the response reported it, the runtime and the visible byte count. Qt-free and network-free: it reads a
// response value only, never sends, never reads a key and never reads the hidden content blocks (MG-1214). Contract:
// specs/2984-mg-2984-cap-provider-privacy-attempt-failure-class-pcps/contracts/attempt-class.md.
#include <cstdint>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

enum class AttemptClass { Answered, Truncated, ContextExhausted, Refusal, Empty, Failed };
// answered | truncated | context_exhausted | refusal | empty | failed
std::string_view attemptClassName(AttemptClass c);

inline constexpr std::size_t kAttemptModelMaxBytes = 128;
inline constexpr std::size_t kAttemptShortMaxBytes = 64;

struct AttemptResponseClass {
    AttemptClass cls = AttemptClass::Failed;
    std::string servedModel;     // as reported by the response (<= 128 bytes); "unreported" when it reported none
    std::string requestedModel;  // as given by the caller (<= 128 bytes)
    std::string runtimeKind;     // claude | local-compatible | mock | offline; "mock" whenever the response is a mock
    bool mock = false;
    std::string providerName;    // <= 64 bytes
    std::int64_t elapsedMs = -1; // the caller's attempt time; -1 when unknown or negative
    std::int64_t visibleBytes = 0;  // UTF-8 byte size of the visible answer text
    std::int64_t toolCalls = 0;
    std::string stopReasonRaw;   // <= 64 bytes
    std::string failureKind;     // only for `failed` ("none" when the kind is none)
    std::string failureCode;     // only for `failed` (<= 64 bytes)
};

// Class order: failed > refusal > context_exhausted > truncated > empty > answered (spec FR-001).
AttemptResponseClass classifyAttemptResponse(const StructuredResponse& r, std::string_view requestedModel, std::int64_t elapsedMs);
// {class, served_model, requested_model, runtime: {kind, mock, provider, elapsed_ms}, visible_bytes, tool_calls, stop_reason_raw,
// failure_kind, failure_code}
Json attemptResponseClassToJson(const AttemptResponseClass& c);

}  // namespace mg::ai
