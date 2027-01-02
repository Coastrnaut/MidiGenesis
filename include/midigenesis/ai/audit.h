#pragma once
// Session audit and replay (MG-180). Pure C++20 in the composition core (no Qt, no network, no I/O). A recording
// wrapper keeps one audit record per provider exchange: provider and model identity, a hash of the request schema
// (tools and output schema), tool names, request and response hashes, usage, stop reason (normalized and the provider's
// own text), the measured latency of the call (format 2) and failure code. With
// transcripts enabled it also keeps the MG-179-redacted request and response so a replay provider can feed the
// recorded answers back, offline and in order, to the deterministic pipeline: the accepted score is reproduced
// byte-for-byte. Network model output itself is nondeterministic; re-sending a request is not a replay.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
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
// MG-1368: cache only on a Claude call made with prompt caching on: {"prefix": true, "kind": "ephemeral", "marked": [...]}.
// MG-1357: connect_ms and first_byte_ms (ms from transport start) only when the transport measured them; never hashed.
inline constexpr const char* kAuditRecordOptionalFields[] = {"requested_model", "previous_capability_fingerprint", "model_reported",
                                                             "effort_accepted", "cache", "connect_ms", "first_byte_ms"};
inline constexpr const char* kAuditTranscriptFields[] = {"request", "response_text", "tool_calls", "stop_reason", "usage", "redaction_altered"};

// MG-2357: the fields of the audit-level "run_setup" object (hashes, identities and numbers only, never text). Written
// when the run sent at least one request; absent in audits written before it, which read as "setup unknown".
inline constexpr const char* kRunSetupFields[] = {"prompt_format", "system_hash", "brief_hash", "tools", "tool_schema_hash", "output_schema_hash",
                                                  "budget", "model_requested", "effort", "temperature", "max_output_tokens", "provider_class",
                                                  "mock", "contract_changed", "contract_fingerprint"};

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
    // MG-1368: the cache settings of a Claude call made with prompt caching on: {"prefix": true, "kind": "ephemeral",
    // "marked": ordered subset of "system", "tools", "turn:<n>"}. JSON "cache", absent otherwise (and in older audits).
    std::optional<Json> cache;
    // MG-1357: the transport's connection set-up and first-byte times (ms, 0 <= connect <= first byte <= latency);
    // JSON "connect_ms", "first_byte_ms", written only when measured (absent in older audits and calls that never
    // reached the network). Not part of any hash or the reproducibility manifest.
    std::optional<std::int64_t> connectMs, firstByteMs;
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
    // the requested or served id differs from it or the answer named no model (MG-1331: read it through pinStatus);
    // capabilityProbe: always not_probed (no probe request is ever sent).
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

// MG-2357: which prompt template the host used; an empty name is undeclared (JSON prompt_format null, "unknown").
struct PromptFormatDeclaration {
    std::string name;     // e.g. song.plan
    std::string version;  // e.g. 2
};

// MG-2357: what one run was asked to do and with which settings. Taken from the first request handed to the provider,
// the host's declarations and the first answer (effort). The task contract is prompt format, system prompt, brief, tool
// set, output schema and budget caps; the rest are the provider's own settings. The hashes are over the redacted texts.
struct RunSetup {
    PromptFormatDeclaration promptFormat;
    std::string systemHash, briefHash;     // SHA-256 of the system prompt and of the first user turn
    std::vector<std::string> tools;        // tool names in the order offered
    std::string toolSchemaHash;            // SHA-256 over every tool's name, description and input schema
    std::string outputSchemaHash;          // empty: the request asked for no output schema
    std::optional<BudgetLimits> budget;    // the caps the run was held to; nullopt: not declared
    std::string modelRequested;
    std::string effort;                    // as sent; empty: none sent
    std::optional<double> temperature;     // as declared by the route that sends it; nullopt: none sent or not declared
    int maxOutputTokens = 0;
    std::string providerClass;
    bool mock = false;
    bool contractChanged = false;          // a later request of the run used another system prompt, tool set or output schema
};
// SHA-256 over the canonical JSON of the six task-contract fields.
std::string contractFingerprint(const RunSetup& s);

// MG-1331: what one call shows about its pinned model, in plain words: "held" (the answer named exactly the pin), "not
// held" (another model was asked for or answered), "not reported" (the answer named no model, or there was no answer) and
// "not proven" (a record of an older build that says the pin was held although its answer named no model). "" without a pin.
// A record from before MG-3798 can not say that the answer named no model; it reads as the older build wrote it.
std::string_view pinStatus(const AuditRecord& r);

// MG-1329/MG-1331: why a pinned run stopped. The value lasts until the person connects again or changes the pin.
enum class PinStopReason { None, Mismatch, NotReported };
using PinStop = std::atomic<PinStopReason>;
inline constexpr const char* kPinMismatchCode = "connect.served_model_mismatch";        // the answer named another model
inline constexpr const char* kPinNotReportedCode = "connect.served_model_not_reported";  // the answer named no model
// MG-4969: true for an answer that arrived and was refused for its model (its text is in refusedText); false for a later request
// that the same stop refused before it was sent, although the code is the same.
bool answeredByOtherModel(const StructuredResponse& r);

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
    // MG-2357: the host's declarations for the run setup; not serialised here, RecordingProvider copies them into runSetup
    // on the first request. The provider factory declares the caps it enforces and the temperature its local route sends.
    PromptFormatDeclaration promptFormat;
    std::optional<BudgetLimits> declaredBudget;
    std::optional<double> declaredTemperature;
    std::optional<RunSetup> runSetup;  // JSON "run_setup"; nullopt: setup unknown (nothing sent, or an older audit)
    // MG-1155: the model facts the host learned from metadata (MG-588) for the capability check; empty = only the
    // adapter's declaration is known. Not serialised. capabilityBase: the run's first provider-and-model fingerprint
    // per provider and model (a later different one stops the run's sends with capability.changed).
    CapabilityHints capabilityHints;
    std::map<std::string, std::string> capabilityBase;
    bool capabilityStopped = false;  // set by the first capability.changed refusal: every later send is refused too
    // MG-1329: set by the first answer that did not name the pinned model; every later send with the same value is refused
    // before the provider. Shared by the chains of one window (ProviderFactory::clearPinStops); empty: this audit's own.
    std::shared_ptr<PinStop> pinStop;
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
// MG-1331: a pinned call also has pin_status, the words of pinStatus.
struct AuditExport {
    Json calls = Json::array();
    Json summary = Json::array();
    std::string jsonl;
};
AuditExport exportAudit(const SessionAudit& a, const PriceTable& prices);
// MG-5035: the record proves that the call was refused before it was sent, so it cost nothing. The calls and the session total of the
// export (audit_cost.h) ask the same rule.
bool neverSent(const AuditRecord& r);

// MG-2357: two runs side by side, only when both ran under one task contract. `reasons` names every contract field that
// differs or is unknown on either side (prompt_format, system_hash, brief_hash, tool_schema_hash, output_schema_hash,
// budget), or setup_unknown or contract_changed; when it is not empty the runs are not comparable and `runs` stays empty.
// `runs` holds recorded facts per run in the order given: provider, provider_class, mock, model_requested, models_served,
// effort, temperature, max_output_tokens, calls, failures, usage, usage_unreported_calls, latency_ms_total (null when any
// call's is unknown), outcome (accepted | answered | no_calls | the last failure code) and accepted_score_hash. It ranks
// nothing and reads no transcript.
struct AuditComparison {
    bool comparable = false;
    std::vector<std::string> reasons;
    Json runs = Json::array();
    bool mock = false;  // a run used a mock or replay provider: not evidence about a real model
};
AuditComparison compareAudits(const SessionAudit& a, const SessionAudit& b);
Json auditComparisonJson(const AuditComparison& c);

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
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }

private:
    void noteRunSetup(const StructuredRequest& req, const StructuredResponse& answer);  // MG-2357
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
