#pragma once
// MG-2984 (new capability provider-privacy: attempt.failure-class): the class of one provider response (one attempt),
// with the served model as reported, the runtime and the visible byte count. Qt-free; sends nothing, reads no key and
// never reads StructuredResponse::contentBlocks (hidden reasoning is never counted or copied).
#include <cstdint>
#include <string>
#include <string_view>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

// Decided in this order (FR-001): failed > refusal > context_exhausted > truncated > empty > answered.
enum class AttemptClass { Answered, Truncated, ContextExhausted, Refusal, Empty, Failed };
std::string_view attemptClassName(AttemptClass c);  // answered | truncated | context_exhausted | refusal | empty | failed

inline constexpr std::size_t kAttemptModelMaxBytes = 128;
inline constexpr std::size_t kAttemptProviderMaxBytes = 64;
inline constexpr std::size_t kAttemptStopReasonMaxBytes = 64;
inline constexpr std::size_t kAttemptFailureCodeMaxBytes = 64;

struct AttemptResponseClass {
    AttemptClass cls = AttemptClass::Failed;
    std::string servedModel;     // as reported, at most 128 bytes; "unreported" when empty
    std::string requestedModel;  // as given by the caller, at most 128 bytes
    std::string runtimeKind;     // claude | local-compatible | mock | offline; mock whenever the response is a mock
    bool mock = false;
    std::string provider;        // at most 64 bytes
    std::int64_t elapsedMs = -1; // -1 when unknown or negative
    std::int64_t visibleBytes = 0;  // UTF-8 byte size of the visible text
    std::int64_t toolCalls = 0;
    std::string stopReasonRaw;   // at most 64 bytes
    std::string failureKind;     // only for failed ("none" when the kind is none); empty otherwise
    std::string failureCode;     // only for failed, at most 64 bytes
};

AttemptResponseClass classifyAttemptResponse(const StructuredResponse& r, std::string_view requestedModel,
                                             std::int64_t elapsedMs);
// Keys: class, served_model, requested_model, runtime {kind, mock, provider, elapsed_ms}, visible_bytes, tool_calls,
// stop_reason_raw, failure_kind, failure_code.
Json attemptResponseClassToJson(const AttemptResponseClass& c);

}  // namespace mg::ai
