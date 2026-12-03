#pragma once
// Session audit and replay (MG-180). Pure C++20 in the composition core (no Qt, no network, no I/O). A recording
// wrapper keeps one audit record per provider exchange: provider and model identity, a hash of the request schema
// (tools and output schema), tool names, request and response hashes, usage, stop reason and failure code. With
// transcripts enabled it also keeps the MG-179-redacted request and response so a replay provider can feed the
// recorded answers back, offline and in order, to the deterministic pipeline: the accepted score is reproduced
// byte-for-byte. Network model output itself is nondeterministic; re-sending a request is not a replay.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr const char* kNondeterminismNote =
    "Model provider output is nondeterministic: sending the same request again can return a different answer. Only replaying the "
    "recorded transcript of this session reproduces its results; MidiGenesis's own composition steps are deterministic.";
inline constexpr int kAuditFormatVersion = 1;
inline constexpr std::size_t kMaxAuditRecords = 1000;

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
    std::string stopReason;
    std::string failureCode;
    std::string failureKind;
    int failureStatus = 0;
    std::string requestId;  // secret-redacted
    TokenUsage usage;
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
