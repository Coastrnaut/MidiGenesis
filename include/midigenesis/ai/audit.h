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
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/capability_fingerprint.h"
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
// ("Recorded fields") lists the same fields; `mg_repo_check audit-fields` (CTest docs.audit_fields) keeps the
// lists equal, and core.provider_ops checks that auditToJson writes exactly these fields.
inline constexpr const char* kAuditRecordFields[] = {"seq",          "provider",      "provider_kind",   "mock",           "model",
                                                     "schema_hash",  "request_hash",  "request_hash_version", "request_hash_v1", "response_hash",   "tools",          "stop_reason",
                                                     "stop_reason_raw", "latency_ms", "failure_code",    "failure_kind",   "failure_status",
                                                     "request_id",   "usage",         "selection",       "pinned_model",   "pin_held",
                                                     "capability_probe", "provider_class", "runtime",     "weight_format",  "quantisation",
                                                     "capability_fingerprint", "effort_sent"};
// Written only when it applies: the requested (pinned) model id when the provider served a different id (mismatch item 3).
// MG-3798: model_reported (false) only on an accepted answer that named no model.
// MG-1155: previous_capability_fingerprint only on a capability.changed refusal (the run's first fingerprint).
// MG-2596: effort_accepted only on a local-compatible call that handed a reasoning setting over (honoured | ignored | unknown).
inline constexpr const char* kAuditRecordOptionalFields[] = {"requested_model", "previous_capability_fingerprint", "model_reported",
                                                             "effort_accepted"};
inline constexpr const char* kAuditTranscriptFields[] = {"request", "response_text", "tool_calls", "stop_reason", "usage", "redaction_altered"};

// MG-677 (R6-043): local-model telemetry. Every record carries provider_class (mock | replay | local | cloud | offline)
// and runtime, weight_format and quantisation. The three telemetry values are the run's declared local-model
// configuration on `local` records, kTelemetryNotApplicable on every other class and kTelemetryUnknown on a local record
// without a declaration; they are never probed (no request is sent to learn them) and never empty. Declared values are
// secret- and path-redacted and cut to kTelemetryMaxChars before they are stored. The format version stays 2: older
// audits read with telemetry unknown and a class derived from provider_kind, mock and provider name.
inline constexpr const char* kTelemetryUnknown = "unknown";
inline constexpr const char* kTelemetryNotApplicable = "not_applicable";
inline constexpr std::size_t kTelemetryMaxChars = 64;

// What the host declares for a local model (for example from the local server's model listing it already showed the
// person). An empty member is undeclared.
struct LocalModelDeclaration {
    std::string runtime;       // e.g. llama.cpp, mlx
    std::string weightFormat;  // e.g. gguf, safetensors
    std::string quantisation;  // e.g. Q4_K_M, 8bit
};

// replay: mock and the provider name starts with "replay:"; mock: any other mock; local: local-compatible on this
// machine; cloud: claude, or a local-compatible endpoint that is remote; offline: the offline provider (or unknown kind).
std::string providerClassFor(const std::string& providerKind, bool remote, bool mock, const std::string& providerName);
// Secret and path redaction plus the kTelemetryMaxChars cut, for every identity or code copied into a record or export.
std::string redactTelemetryValue(const std::string& value);

// SHA-256 (lowercase hex) over canonical JSON (sorted keys), see specs/180-mg-180-session-audit-and-replay/research.md R2.
std::string requestSchemaHash(const StructuredRequest& r);  // {"output_schema", "tools":[{"input_schema","name"}]}
std::string requestHash(const StructuredRequest& r);        // {"max_tokens","model","schema_hash","system","turns"}
// MG-4170: request fingerprint versions. Version 1 (requestHash(r) above, unchanged) covers each turn's role and text
// only; it stays the identifier of provider-run manifests, album bible records, the batch fingerprint and the
// workspace's provider audit rows. Version 2 also covers, for each turn that has them, the tool calls
// ({"id","input","name"}) and the tool results ({"content","error","for"}) under "tool_calls" / "tool_results"; a
// turn without them is written as in version 1, so a request without tools has the same value in both versions.
// Content blocks (MG-1214) are never part of either version. The session audit records and replays version 2.
inline constexpr int kRequestHashVersion = 2;
std::string requestHash(const StructuredRequest& r, int version);  // version 1 or 2
std::string responseHash(const StructuredResponse& r);      // {"stop_reason","text","tool_calls":[{"id","input","name"}]}

struct AuditTranscript {
    std::string request;       // redacted system + turns (with their tool calls and tool results, MG-4171), for review
    std::string responseText;  // redacted answer text (what replay serves)
    std::string partText;      // MG-4260: redacted refusedText; for the song's encrypted copy, never serialised or replayed
    std::vector<ToolCall> toolCalls;  // MG-4171: every string value of each input redacted like the text (replay serves these)
    std::string stopReason;
    TokenUsage usage;
    // Redaction changed what a replay serves (the answer text or a tool call input, MG-4171): a replay may not reproduce
    // the original. Request redaction alone does not set it.
    bool redactionAltered = false;
};

struct AuditRecord {
    int seq = 0;
    std::string provider;
    std::string providerKind;
    bool mock = false;
    std::string model;           // the model id the provider served (its answer's model), else the requested id
    std::string requestedModel;  // fix 2026-12-03: the requested (e.g. pinned) id when it differs from `model`; JSON
                                 // "requested_model", written only then (older audits without it read as equal)
    // MG-3798: false when an accepted answer named no model (`model` then holds the requested id); JSON "model_reported",
    // written only when false (audits without it read as reported).
    bool modelReported = true;
    // MG-2620: the effort value this call carried when handed to the transport (at most 16 printable characters);
    // JSON "effort_sent", null when none was sent (and in audits written before it).
    std::string effortSent;
    // MG-2596: whether the local runtime's own report shows the reasoning setting was followed: "" (no verdict: no setting
    // handed over, not local-compatible, or mock) | honoured | ignored | unknown (reasoningVerdict). JSON "effort_accepted",
    // written only when non-empty; absent in older audits (no verdict).
    std::string effortAccepted;
    std::string schemaHash;
    std::string requestHash;
    // MG-4170: the fingerprint version requestHash was made with. Valid values: 1, 2. JSON "request_hash_version",
    // always written; audits written before it have none and read as 1. A replay compares in this version.
    int requestHashVersion = kRequestHashVersion;
    // MG-4170 FR-008: the version-1 fingerprint of the same request, kept beside a version-2 value so a diverged
    // replay can say whether only a tool call or tool result differs. JSON "request_hash_v1", always written; empty
    // in audits written before it.
    std::string requestHashV1;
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
    // MG-677 (R6-043): see kTelemetryUnknown above. Never empty.
    std::string providerClass = "offline";
    std::string runtime = kTelemetryUnknown;
    std::string weightFormat = kTelemetryUnknown;
    std::string quantisation = kTelemetryUnknown;
    // MG-1155: mg.capfp/1:<hex> of the provider and model facts this request was checked against ("none" for the
    // offline provider; "unknown" in audits written before MG-1155). previousCapabilityFingerprint: set only on a
    // capability.changed refusal (JSON "previous_capability_fingerprint", optional).
    std::string capabilityFingerprint = kCapabilityUnknown;
    std::string previousCapabilityFingerprint;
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
    // MG-677 (R6-043): the run's local-model declaration; RecordingProvider stamps it on `local` records. Not serialised
    // at audit level (each record carries the values it was recorded with).
    LocalModelDeclaration localModel;
    // MG-1155: the model facts the host learned from metadata (MG-588) for the capability check; empty = only the
    // adapter's declaration is known. Not serialised. capabilityBase: the run's first provider-and-model fingerprint
    // per provider and model (a later different one stops the run's sends with capability.changed).
    CapabilityHints capabilityHints;
    std::map<std::string, std::string> capabilityBase;
    bool capabilityStopped = false;  // set by the first capability.changed refusal: every later send is refused too
};

Json auditToJson(const SessionAudit& a);
// MG-1155 (FR-003): the run record's `capability_fingerprints`: one {provider, model, fingerprint} object per distinct
// value over the audits' records, sorted by provider, model and fingerprint. The offered tool schemas are a fact, so a
// model used with two tool sets is listed once per set. Empty when nothing was recorded.
Json capabilityFingerprintsJson(const std::vector<const SessionAudit*>& audits);
// MG-2322: the audit's `model_support` member: one mg.model_support/1 record per provider and requested model, sorted;
// auditFromJson ignores it. Not part of any capability fingerprint.
Json modelSupportJson(const SessionAudit& a);
Result<SessionAudit> auditFromJson(const Json& j);  // audit.format | audit.version
void markAccepted(SessionAudit& a, const std::string& scoreHash);

// MG-677 (R6-043): content-free export of an audit. `calls`: one object per record, sorted by seq, with exactly the keys
// seq, provider, class, model, runtime, weight_format, quantisation, stop_reason, stop_reason_raw, failure_code,
// failure_kind, tokens {input, output, cache_creation, cache_read, reasoning, reported}, usd (0 for mock and replay, the
// user-priced estimate when `prices` has the model and usage was reported, else null), millis (latency or null) and
// tool_count. `summary`: one object per configuration (provider, class, model, runtime, weight_format, quantisation),
// sorted by the canonical JSON of the configuration, with configuration, calls, failures, tokens {input, output,
// cache_creation, cache_read, reasoning, unreported_calls}, usd (sum, null when any call is unknown), usd_unknown_calls,
// millis_total, millis_known_calls and stop_reasons {name: count}. `jsonl`: every call with "line":"call", then every
// summary with "line":"summary", canonical JSON, one per line, each ended by a newline (empty audit: empty text). No
// text, transcript, tool name or argument, request id or hash is read; every copied string goes through
// redactTelemetryValue. Deterministic: the same audit and prices give the same bytes.
// MG-2646: each call also has effort_sent (the effort sent, null when none), requested_model (the asked-for or pinned
// id; equal to model when the provider served what was asked) and served_matches_requested; each summary also has
// effort_sent {value: count, calls without effort under "none"} and served_mismatch_calls (configuration unchanged).
// MG-2647: each call also has capability_fingerprint (mg.capfp/1:<hex>, none or unknown; anything else exports as
// unknown), app_version (the audit's build, or unknown), selection, pin_held and unavailable: the names of its exported
// fields whose value is unknown, in the order model, millis, usd, tokens, stop_reason_raw, effort_sent, runtime,
// weight_format, quantisation, capability_fingerprint, app_version.
struct AuditExport {
    Json calls = Json::array();
    Json summary = Json::array();
    std::string jsonl;
};
AuditExport exportAudit(const SessionAudit& a, const PriceTable& prices);

// Outermost decorator: forwards every request and records it in `audit` (which must outlive the provider).
// MG-2596: the verdict for a reasoning setting handed to a local server, from the reply's own report only (no request,
// no reasoning text): "" when effortSent is empty; "off" -> honoured when the breakdown is reported with 0 reasoning
// tokens, ignored when above 0; low | medium | high -> honoured when reported above 0; every other case unknown.
std::string reasoningVerdict(const std::string& effortSent, const TokenUsage& usage);

// MG-4207: the kept transcript of one exchange, redacted as RecordingProvider redacts it (MG-4171): the request text with
// its tool calls and tool results, the answer text and every string value of each tool call input. One builder for the
// session audit and the song's encrypted transcripts.
AuditTranscript keptTranscript(const StructuredRequest& req, const StructuredResponse& resp, const PrivacyPolicy& policy);
// MG-4207: the answer as the song keeps it: the redacted answer text (or the part of it that came, MG-4260), then one line per tool call,
// "tool_call <name> <id>: <redacted input>".
std::string keptAnswerText(const AuditTranscript& t);
// MG-4207: false when the exchange has neither request nor answer text (no system text, no turn text, tool call or tool
// result, no answer text or tool call); such an exchange keeps no transcript.
bool exchangeHasText(const StructuredRequest& req, const StructuredResponse& resp);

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
