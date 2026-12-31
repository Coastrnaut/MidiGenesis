#pragma once
// Fault-injection decorator over the scripted mock provider (MG-656, R6-032). Pure C++20 in the composition core: no Qt,
// no network, no clock, no sleeping. It wraps a ScriptedModelProvider (authored replies) and, on a declared schedule,
// replaces the reply of a counted call by a refusal, malformed output, a truncated stream, a timeout, HTTP 429 or 5xx, or
// an uncertain delivery, or annotates it with simulated latency or a reported token usage. It replays nothing (recorded
// replies come only from ReplayProvider) and adds no scripted-reply logic: every counted call consumes exactly one
// authored reply of the inner provider. The decorator is always a mock: isMock() is true, every response is stamped
// isMock with provider kind `mock`, every fault record carries the label `mock` and a cost of 0 USD. It never retries
// and never resends (an uncertain delivery is reported, not repeated). For offline dry runs of provider experiments.
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kFaultScheduleFormat = "mg.fault_schedule";
inline constexpr const char* kFaultRecordsFormat = "mg.fault_records";
inline constexpr const char* kAuthoredRepliesFormat = "mg.authored_replies";
inline constexpr int kFaultFormatVersion = 1;
inline constexpr const char* kMockLabel = "mock";

// `None` is the record value of a call without a schedule entry; it is never accepted in a schedule.
enum class FaultClass { None, Refusal, MalformedOutput, TruncatedStream, Timeout, RateLimited, ServerError, UncertainDelivery, Latency, Usage,
                        OutputLimit };  // output_limit (MG-4205): cut before any answer, as the Claude adapter reports it (response.truncated)
std::string faultClassName(FaultClass c);                       // none | refusal | malformed_output | ... | usage | output_limit
std::optional<FaultClass> parseFaultClass(std::string_view s);  // schedulable classes only (not "none")

struct FaultEntry {
    int call = 0;                   // 1-based counted call, unique within a schedule
    FaultClass fault = FaultClass::None;
    int httpStatus = 0;             // rate_limited: 429; server_error: 500-599 (default 500); 0 otherwise
    int retryAfterMs = -1;          // rate_limited only; -1 = none given
    std::int64_t latencyMs = 0;     // simulated, recorded only; any class
    std::int64_t inputTokens = 0;   // usage only
    std::int64_t outputTokens = 0;  // usage only
    std::optional<std::string> text;  // malformed_output only (default `{"malformed": `)
};

struct FaultSchedule {
    std::string id;
    std::vector<FaultEntry> entries;  // sorted by call
};

// {"format":"mg.fault_schedule","version":1,"id":..,"faults":[{"call":N,"fault":<class>,...}]}. Error codes:
// fault.schedule_format, fault.unknown_class, fault.unknown_key, fault.call_range, fault.duplicate_call,
// fault.status_range, fault.negative_value, fault.cost_nonzero, fault.missing_tokens (messages name the entry index).
Result<FaultSchedule> faultScheduleFromJson(const Json& j);
Result<FaultSchedule> parseFaultSchedule(std::string_view text);

// Authored reply fixture {"format":"mg.authored_replies","version":1,"replies":[{"text","stop_reason","tool_calls"}]}
// into StructuredResponse values for a ScriptedModelProvider (data loading only). Error code: replies.format.
// MG-1260: a reply may carry "usage": {"input_tokens": N, "output_tokens": N} (whole numbers >= 0), read as reported
// usage; without it the reply reports no usage, as before.
Result<std::vector<StructuredResponse>> authoredRepliesFromJson(const Json& j);

enum class DeliveryOutcome { Delivered, Failed, Uncertain };
std::string deliveryOutcomeName(DeliveryOutcome d);  // delivered | failed | uncertain

struct FaultRecord {
    int call = 0;
    FaultClass fault = FaultClass::None;
    FailureKind failureKind = FailureKind::None;
    std::string failureCode;
    int httpStatus = 0;
    std::int64_t latencyMs = 0;
    TokenUsage usage;
    DeliveryOutcome delivery = DeliveryOutcome::Delivered;
};

class FaultInjectionProvider : public ModelProvider {
public:
    FaultInjectionProvider(std::unique_ptr<ScriptedModelProvider> inner, FaultSchedule schedule);
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    // The inner capabilities with kind Mock, not remote, no credential and no consent needed.
    ProviderCapabilities capabilities() const override;
    StructuredResponse send(const StructuredRequest& req) override;  // never throws, never retries, never sleeps
    void cancel() override { inner_->cancel(); cancelled_ = true; }
    void resetCancel() override { inner_->resetCancel(); cancelled_ = false; }  // MG-832
    bool sharesTrackNames() const override { return inner_->sharesTrackNames(); }

    int counted() const { return counted_; }
    const std::vector<FaultRecord>& records() const { return records_; }
    std::vector<int> notReached() const;  // schedule calls above the last counted call
    const ScriptedModelProvider& inner() const { return *inner_; }
    const FaultSchedule& schedule() const { return schedule_; }

private:
    std::unique_ptr<ScriptedModelProvider> inner_;
    FaultSchedule schedule_;
    std::vector<FaultRecord> records_;
    int counted_ = 0;
    bool cancelled_ = false;
};

// Canonical (sorted-key) export of the records: {"format":"mg.fault_records","version":1,"label":"mock","provider",
// "schedule_id","cost_usd":0,"records":[...],"not_reached":[...]}; no prompt or answer text, no credentials.
Json faultRecordsToJson(const FaultInjectionProvider& p);

// FR-011 label checks: one message per item lacking the mock label (or with a cost other than 0); empty = all labelled.
std::vector<std::string> mockLabelViolations(const StructuredResponse& r);
std::vector<std::string> mockLabelViolations(const Json& faultRecords);
std::vector<std::string> mockLabelViolations(const SessionAudit& audit);

// Provider-factory registration: the same function type as mg::orch::ProviderFactory; every call builds a fresh
// ScriptedModelProvider over the authored replies and a fresh decorator (starting at call 1). caps.kind is forced to Mock.
using ModelProviderFactory = std::function<std::unique_ptr<ModelProvider>()>;
ModelProviderFactory faultInjectionProviderFactory(std::string name, ProviderCapabilities caps, std::vector<StructuredResponse> authoredReplies,
                                                   FaultSchedule schedule);

}  // namespace mg::ai
