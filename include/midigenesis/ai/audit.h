#pragma once
// Session audit and replay (MG-180). Pure C++20 in the composition core (no Qt, no network, no I/O). A recording
// wrapper keeps one audit record per provider exchange: provider and model identity, a hash of the request schema
// (tools and output schema), tool names, request and response hashes, usage, stop reason (normalized and the provider's
// own text), the measured latency of the call (format 2) and failure code. With
// transcripts enabled it also keeps the MG-179-redacted request and response so a replay provider can feed the
// recorded answers back, offline and in order, to the deterministic pipeline: the accepted score is reproduced
// byte-for-byte. Network model output itself is nondeterministic; re-sending a request is not a replay.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kNondeterminismNote =
    "Model provider output is nondeterministic: sending the same request again can return a different answer. Only replaying the "
    "recorded transcript of this session reproduces its results; MidiGenesis's own composition steps are deterministic.";
// Format 2 (fix after MG-180, research audit gap 4): each record also carries the measured latency of the provider call
// and the provider's own stop reason. Format 1 files stay readable; their latency and raw stop reason are unknown.
inline constexpr int kAuditFormatVersion = 2;
inline constexpr std::size_t kMaxAuditRecords = 1000;

// Recorded fields (research paper-code mismatch item 4). By default an audit record stores hashes, identities, counts
// and the outcome, never prompt or answer text: exactly the JSON fields of kAuditRecordFields. Only with the opt-in
// transcript (RecordingProvider recordTranscript = true) does a record also carry a "transcript" object with exactly
// the fields of kAuditTranscriptFields: the MG-179-redacted request and answer text, tool calls, stop reason, usage
// and the redaction flag. latency_ms is omitted when unknown (format 1). docs/guides/privacy-security.md
// ("Recorded fields") lists the same fields; scripts/audit_fields_doc_check.py (CTest docs.audit_fields) keeps the
// lists equal, and core.provider_ops checks that auditToJson writes exactly these fields.
inline constexpr const char* kAuditRecordFields[] = {"seq",          "provider",      "provider_kind",   "mock",           "model",
                                                     "schema_hash",  "request_hash",  "response_hash",   "tools",          "stop_reason",
                                                     "stop_reason_raw", "latency_ms", "failure_code",    "failure_kind",   "failure_status",
                                                     "request_id",   "usage",         "selection",       "pinned_model",   "pin_held",
                                                     "capability_probe"};
// Written only when it applies: the requested (pinned) model id when the provider served a different id (mismatch item 3).
inline constexpr const char* kAuditRecordOptionalFields[] = {"requested_model"};
inline constexpr const char* kAuditTranscriptFields[] = {"request", "response_text", "tool_calls", "stop_reason", "usage", "redaction_altered"};

// SHA-256 (lowercase hex) over canonical JSON (sorted keys), see specs/180-mg-180-session-audit-and-replay/research.md R2.
std::string requestSchemaHash(const StructuredRequest& r);  // {"output_schema", "tools":[{"input_schema","name"}]}
std::string requestHash(const StructuredRequest& r);        // {"max_tokens","model","schema_hash","system","turns"}
std::string responseHash(const StructuredResponse& r);      // {"stop_reason","text","tool_calls":[{"id","input","name"}]}

struct AuditTranscript {
    std::string request;       // redacted system + turns, for review
    std::string responseText;  // redacted answer text (what replay serves)
    std::vector<ToolCall> toolCalls;
    std::string stopReason;
    TokenUsage usage;
    bool redactionAltered = false;  // redaction changed the answer: a replay may not reproduce the original
};

struct AuditRecord {
    int seq = 0;
    std::string provider;
    std::string providerKind;
    bool mock = false;
    std::string model;           // the model id the provider served (its answer's model), else the requested id
    std::string requestedModel;  // fix 2026-12-03: the requested (e.g. pinned) id when it differs from `model`; JSON
                                 // "requested_model", written only then (older audits without it read as equal)
    std::string schemaHash;
    std::string requestHash;
    std::string responseHash;  // empty for failures
    std::vector<std::string> tools;
    std::string stopReason;     // normalized stop reason name
    std::string stopReasonRaw;  // the provider's own stop reason text; empty = unknown (format 1 or none reported)
    // Wall-clock latency of the provider call in ms (steady clock, measured around the wrapped send); nullopt =
    // unknown (format 1 audits), never 0 by default.
    std::optional<std::int64_t> latencyMs;
    std::string failureCode;
    std::string failureKind;
    int failureStatus = 0;
    std::string requestId;  // secret-redacted
    TokenUsage usage;
    // MG-657 (R6-044): the run's model selection on every record. selection: none | pinned | newest | best_available
    // (older audits read as none); pinnedModel: the pin, empty unless pinned; pinHeld: false only when a pin exists and
    // the requested or served id differs from it; capabilityProbe: always not_probed (no probe request is ever sent).
    std::string selection = "none";
    std::string pinnedModel;
    bool pinHeld = true;
    std::string capabilityProbe = kCapabilityProbeNotProbed;
    std::optional<AuditTranscript> transcript;
};

struct SessionAudit {
    int version = kAuditFormatVersion;
    std::string sessionId;
    std::string appVersion;
    std::string createdUtc;
    std::string nondeterminism = kNondeterminismNote;
    bool transcriptIncluded = false;
    // declared capabilities of the recorded provider chain (JSON "capabilities"; declared by the adapter, never probed;
    // replay reports the same so the pipeline builds identical requests)
    int maxOutputTokens = 0;
    bool toolUse = false, structuredOutput = false, systemPrompt = true;
    std::vector<AuditRecord> records;
    int overflow = 0;  // records not stored because of kMaxAuditRecords
    std::string acceptedScoreHash;
    // MG-657 (R6-044): the run's model selection (JSON "model_selection", the run-record fragment of
    // selectionRecordToJson). Set it from ConnectResult::selection before the first call; RecordingProvider stamps
    // every record from it and, for a pinned run, refuses a request for any other model before the provider sees it.
    ModelSelectionRecord modelSelection;
};

Json auditToJson(const SessionAudit& a);
Result<SessionAudit> auditFromJson(const Json& j);  // audit.format | audit.version
void markAccepted(SessionAudit& a, const std::string& scoreHash);

// Outermost decorator: forwards every request and records it in `audit` (which must outlive the provider).
class RecordingProvider : public ModelProvider {
public:
    RecordingProvider(ModelProvider& inner, SessionAudit& audit, bool recordTranscript, PrivacyPolicy policy);
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832

private:
    ModelProvider& inner_;
    SessionAudit& audit_;
    bool transcript_;
    PrivacyPolicy policy_;
    int seq_ = 0;
};

// Feeds a recorded session back offline. Never a real model: isMock() is true and the name starts with "replay:".
class ReplayProvider : public ModelProvider {
public:
    explicit ReplayProvider(SessionAudit audit);
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override;
    StructuredResponse send(const StructuredRequest& req) override;
    int served() const { return next_; }
    bool redactionAltered() const { return altered_; }

private:
    SessionAudit audit_;
    std::string name_;
    int next_ = 0;
    bool altered_ = false;
};

}  // namespace mg::ai
