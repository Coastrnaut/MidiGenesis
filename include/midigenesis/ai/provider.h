#pragma once
// Provider contract (MG-167). Pure C++20, no network, no Qt: capabilities, structured request/response, tool
// calls, token usage, normalised stop reasons and typed failures shared by every model provider. Transports
// (local OpenAI-compatible, Claude Messages API) live in the optional Qt service layer and implement
// ModelProvider. Mock providers test protocols only and are never reported as real model results.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/rate_limit.h"
#include "midigenesis/ai/send_material.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

enum class ProviderKind { Offline, LocalCompatible, Claude, Mock };
std::string providerKindName(ProviderKind k);  // offline | local-compatible | claude | mock

// Declared capabilities (fix 2026-12-03): what the adapter states for its provider kind and settings (and, for Claude,
// what the model list and the documented capability table report). Nothing here is measured: MidiGenesis sends no
// probe request, so a model that does not honour a declared capability fails on its first real request instead. The
// serialized key "capabilities" (session audit, provider profile) keeps this meaning: declared, not probed.
struct ProviderCapabilities {
    ProviderKind kind = ProviderKind::Offline;
    bool remote = false;             // contacts a host other than this machine
    bool toolUse = false;
    bool structuredOutput = false;
    bool streaming = false;
    bool systemPrompt = false;
    bool requiresCredential = false;
    bool requiresConsent = false;
    int maxOutputTokens = 0;         // 0 = unknown / not applicable
    // MG-1254: the backend can restrict decoding to an attached grammar of this format ("" = iso-14977-ebnf). Only the
    // OpenAI-compatible adapter sets it, when the person states that their local server accepts GBNF grammars.
    bool grammarConstrained = false;
    std::string grammarFormat;
};
ProviderCapabilities offlineCapabilities();
ProviderCapabilities localCompatibleCapabilities(bool remote);
ProviderCapabilities claudeCapabilities();

struct ToolDefinition {
    std::string name;         // [A-Za-z0-9_-]{1,64}
    std::string description;
    Json inputSchema;         // JSON-Schema object
    bool strict = true;
};
struct ToolCall {
    std::string id;
    std::string name;
    Json input;  // JSON object
};
// MG-174: the answer to one tool call, sent in the user turn that follows the assistant's tool calls.
struct ToolResult {
    std::string toolUseId;  // the id of the tool call it answers (correlation)
    std::string content;
    bool isError = false;
};
struct ChatTurn {
    std::string role;  // "user" | "assistant"; the first turn is "user"
    std::string text;
    std::vector<ToolCall> toolCalls;      // MG-174: assistant turns only
    std::vector<ToolResult> toolResults;  // MG-174: user turns only; answers every call of the previous assistant turn
    // MG-1214: assistant turns only: the answer's content blocks (thinking with signature, redacted_thinking, text,
    // tool_use) in the order returned, kept so the next request sends the turn back unchanged. Empty unless the answer
    // had a thinking or redacted_thinking block. Opaque: never logged, hashed, shown or written to a file.
    std::vector<Json> contentBlocks;
    // MG-5240: with contentBlocks, how many output tokens the service counted for that answer (its output limit when it gave no
    // usage). Read by the input estimate alone. In memory only: not sent, not hashed, not logged, not stored.
    std::int64_t answerTokens = 0;
};
// MG-611/MG-179 privacy fix: one track of the song a request is about, in track order. Read only by the privacy layer
// (PrivacyFilteredProvider): with track names withheld it replaces `name` by `alias` ("<role> <n>", as in the score
// context) in everything sent, tool results and tool inputs included, and restores `name` in the reply. Never sent.
struct TrackAlias {
    std::string name;
    std::string alias;
};
// MG-4749: a request of a run that the person can pause or cancel. `Waits`: the layer waits for its turn; the request doesn't count
// as under way (Yes: go on waiting). `Now`: its turn has come. Yes: send it at once; Wait: the run is paused, give the turn back and
// ask `WhenAllowed`, which waits until the person resumes or cancels. No: the run was stopped.
enum class SendAsk { Waits, Now, WhenAllowed };
enum class SendAnswer { Yes, Wait, No };
struct StructuredRequest {
    std::string model;
    std::string system;
    std::vector<ChatTurn> turns;
    std::vector<ToolDefinition> tools;
    std::optional<Json> outputSchema;  // JSON-Schema object for structured output
    int maxTokens = 1024;
    // MG-625: local reasoning control for OpenAI-compatible local servers: "" = model default (nothing sent), "off" =
    // thinking switched off (chat_template_kwargs.enable_thinking=false), "low" | "medium" | "high" = reasoning_effort.
    // The Claude adapter ignores it (its effort is the MG-588 connection setting). Hashed only when set.
    std::string reasoning;
    // MG-611/MG-179: the song's tracks for the privacy layer (SongScopedProvider sets them); never serialised or hashed.
    std::vector<TrackAlias> songTracks;
    // MG-4338: what the request holds of a song. Nothing said: the shared chain refuses it. Never serialised or hashed.
    SongContent content;
    // MG-833: the role that makes this request (0..32 printable characters, e.g. "lead_composer"); a label for the
    // workspace provider ledger and audit only: never serialised to a provider and never hashed.
    std::string role;
    // MG-1254: optional decoding grammar (ai/grammar_decoding.h attaches it only when the person's option is on and the
    // backend advertises grammarConstrained). Absent: nothing changes (serialised and hashed only when present); a
    // provider that does not accept its format refuses the request before sending (validateRequest).
    struct Grammar {
        std::string id;      // midigenesis.mgl.grammar.v1
        std::string format;  // iso-14977-ebnf | gbnf
        std::string text;
        std::string sha256;  // 64 lowercase hex of text
    };
    std::optional<Grammar> grammar;
    // MG-1330: ask for the stable prefix (system prompt and tool list) to be cached. Default off: nothing changes. The
    // Claude adapter marks the system block and the last tool as a cache breakpoint; the local adapter sends nothing for
    // it. Hashed only when true.
    bool cachePrefix = false;
    // MG-1368: the last turn whose content stays the same across the calls of one conversation (the song context). With
    // cachePrefix the Claude adapter also marks that turn's last block as a cache breakpoint; no later turn is marked.
    // Unset: MG-1330's marking. Never serialised; hashed ("stable_turn") only when cachePrefix is true.
    std::optional<std::size_t> stableContextTurn;
    // MG-4036: the opened song this request carries material of (origin and identity), set by the way that builds it
    // from a song; absent = a way that sends no opened song (or one checked by its caller, MG-3449). Read only by the
    // send-rights check of the provider chain and the consent gate: never serialised, shown to a model or hashed.
    std::optional<sendrights::Material> material;
    // MG-4749: for a layer that waits before it sends this request; see SendAsk. False: end the request, nothing is sent.
    // Empty = no question. Never serialised or hashed.
    std::function<SendAnswer(SendAsk)> askToSend;
    // MG-4749: asked last, directly before the request leaves: after its turn, a wait, a question about the cost, stop and pause
    // (MG-4740: the locks). An error ends this request only, with its code and message; nothing was sent. Asked again after each
    // Resume, on the sending thread. Empty = no question. Never serialised or hashed.
    std::function<Status()> lastCheck;
    // MG-5429: asked by the adapter with the very key that it is about to send, so nothing can change in between. An error sends nothing.
    // Empty = no question. Never serialised or hashed.
    std::function<Status(const std::string& key)> keyCheck;
    // MG-4749: the song already holds a record of this request, where its answer goes. Never serialised or hashed.
    bool recorded = false;
};
struct ProviderFailure;
std::optional<ProviderFailure> refusedAtLast(const StructuredRequest& req);  // MG-4749: the answer of lastCheck; nothing = send it
std::optional<ProviderFailure> refusedKey(const StructuredRequest& req, const std::string& key);  // MG-5429: the answer of keyCheck
bool validReasoningSetting(std::string_view value);  // "", off, low, medium, high

enum class StopReason { None, EndTurn, MaxTokens, StopSequence, ToolUse, PauseTurn, Refusal, ContextWindowExceeded, Unknown };
StopReason parseStopReason(std::string_view value);              // Anthropic stop_reason values; "" -> None
StopReason stopReasonFromFinishReason(std::string_view value);   // OpenAI-compatible finish_reason; "" -> None
std::string stopReasonName(StopReason r);

struct TokenUsage {
    std::int64_t inputTokens = 0;
    std::int64_t outputTokens = 0;
    std::int64_t cacheCreationInputTokens = 0;
    std::int64_t cacheReadInputTokens = 0;
    bool reported = false;  // false: the provider did not report usage (never read as "zero tokens")
    // MG-178: hidden reasoning tokens of a reasoning model, when reported; already included in outputTokens
    // (informational). The reasoning text itself is never parsed, returned, logged or stored.
    std::int64_t reasoningTokens = 0;
    // MG-1134: the 1-hour share of cacheCreationInputTokens and the service tier (standard | priority | batch), when the
    // API reports them; 0 and "" = not reported. Read by the usage rows only.
    std::int64_t cacheCreation1hInputTokens = 0;
    std::string serviceTier;
    // MG-1293: true only when the provider gave a reasoning breakdown (reasoningTokens is then meaningful, 0 included);
    // false = not reported, so no message may name hidden reasoning as the cause of a cut-off. In memory only.
    bool reasoningReported = false;
};
// MG-5240: a count of at least one token shows that the request ran, also when the usage as a whole isn't given.
inline bool namesTokens(const TokenUsage& u) {
    return u.inputTokens > 0 || u.outputTokens > 0 || u.cacheCreationInputTokens > 0 || u.cacheReadInputTokens > 0;
}
// A reported tier name, or "" for text that is none of the three documented names.
inline std::string knownServiceTier(const std::string& reported) {
    return reported == "standard" || reported == "priority" || reported == "batch" ? reported : std::string();
}

enum class FailureKind {
    None, Offline, PolicyRefused, ConsentRequired, CredentialMissing, InvalidRequest, Authentication, Permission,
    NotFound, RateLimited, SpendLimit, Overloaded, ServerError, Timeout, Cancelled, Network, MalformedResponse,
    Refusal, Unsupported, RemoteFallbackRefused, LimitExceeded,
    ContextExhausted  // MG-177: the conversation does not fit the model's context window (never retried automatically)
};
std::string failureKindName(FailureKind k);  // snake_case, e.g. rate_limited
std::optional<FailureKind> failureKindFromName(std::string_view name);  // nullopt: no such kind
bool isRetryable(FailureKind k);              // rate_limited, overloaded, server_error, timeout, network
FailureKind failureKindForHttpStatus(int status);

struct ProviderFailure {
    FailureKind kind = FailureKind::None;
    std::string code;      // stable machine code, e.g. net.offline, http.429, provider.malformed
    std::string message;   // human readable; never prompts, bodies or credentials
    int httpStatus = 0;
    bool retryable = false;
    int retryAfterMs = -1;  // -1: none given
    bool held = false;  // MG-2354: sent and possibly processed; not repeated unless the person chooses to retry
    bool knownFree = false;  // MG-5240: true only when the service is known not to bill this failure; in memory only
    bool requestLeft = false;  // MG-3020: the request (or the program that sends it) had started, whatever `kind` says; in memory only
    TokenUsage usage;        // MG-5240: what the service said about the cost, in an error or in an answer that is refused; in memory only
};
ProviderFailure makeFailure(FailureKind kind, std::string code, std::string message, int httpStatus = 0, int retryAfterMs = -1);
std::string describeFailure(const ProviderFailure& f);  // "[kind] code: message"

// MG-4765: the model that gave a stored answer, as the run named it then: its name and the kind of provider (providerKindName).
struct AnsweredBy {
    std::string model, provider;
};
struct StructuredResponse {
    bool ok = false;
    std::string text;
    std::vector<ToolCall> toolCalls;
    StopReason stopReason = StopReason::None;
    std::string stopReasonRaw;
    TokenUsage usage;
    std::string model;
    std::string providerName;
    ProviderKind providerKind = ProviderKind::Offline;
    bool isMock = false;
    std::string requestId;
    ProviderFailure failure;
    // MG-1214: the answer's content blocks in order when it had a thinking or redacted_thinking block (see ChatTurn);
    // empty otherwise and after a refusal or parse failure. Never logged, hashed, shown or written to a file.
    std::vector<Json> contentBlocks;
    // MG-1356: the time the adapter spent reading its key for this request (all attempts for a decorator that sends
    // more than once), 0 when no key was read. Latency timers subtract it; it is never serialised, hashed, logged,
    // written to a transcript or shown.
    std::int64_t credentialReadMs = 0;
    // MG-1357: copied from the transport of the attempt whose answer is returned: ms from its start to the connection
    // accepting the request, and to the first answer byte. Unset when not measured (nothing reached the network). Never
    // serialised to a provider, hashed or shown as model text.
    std::optional<std::int64_t> transportConnectMs, transportFirstByteMs;
    std::optional<RateLimitReading> rateLimit;  // MG-1369: of this answer's headers, when it had any; never sent, stored or shown
    // MG-2620: the provider-native effort value the request carried when it was handed to the transport (Claude
    // output_config.effort; local reasoning_effort or "off"); empty when none was sent or nothing was handed over.
    // Copied into the audit record; never serialised to a provider, hashed or shown as model text.
    std::string sentEffort;
    // MG-4207: the song record row of this exchange (the MG-490 audit seq), set by the song record layer after the row
    // was stored; nullopt when none was stored. A record annotation, not part of the answer: never sent, hashed, shown or
    // written to a transcript. It lets a result say which exchange it came from.
    std::optional<std::int64_t> recordedExchange;
    std::optional<AnsweredBy> answeredBy;  // MG-4765: set only when the answer was stored by an earlier part of the run
    int earlierCalls = 0;  // MG-4765: further requests that earlier parts of the run made for it; they count towards the call limits
    // MG-4260: the words of a reply that arrived and was then refused by the outermost checks (MG-489), or the part of one that
    // came before its stream broke, so `text` is empty. MG-5293: also those of a declined answer; tool calls come after the text.
    // Only for showing it, as plain text, to the person who paid for it: never parsed, applied, sent, hashed, logged or
    // written to a record; with transcripts on it is in the song's encrypted copy. One exception (MG-5293): the words of a plan
    // request that are neither isolationDenied nor refusedRaw, and pass partMayBeKept when they are a part, are kept in the song.
    std::string refusedText;
    bool refusedRaw = false;  // MG-5293: refusedText is a server's body as it came, not the model's words; never stored
    bool isolationDenied = false;  // MG-4612: the outermost checks denied it; no kept transcript holds its text or tool calls
    bool heldInRecord = false;     // MG-5293: the song's record of the run holds the whole answer; set for a recorded single request
};

// MG-5293: the words of an answer for the person, when the run could not use it. In memory only: never in a record, log or hash.
struct UnusedAnswer {
    std::string text;             // as answerForThePerson; "" = there is none
    bool held = false;            // the song's record of the run holds the whole answer
    bool refusedByCheck = false;  // a safety check refused it
    bool raw = false;             // a server's body as it came, not the model's words
    bool brokeOff = false;        // raw, and only as far as it came
};

std::optional<ProviderFailure> validateRequest(const StructuredRequest& req, const ProviderCapabilities& caps);
std::optional<ProviderFailure> validateToolCalls(const std::vector<ToolCall>& calls);

class ModelProvider {
public:
    virtual ~ModelProvider() = default;
    virtual std::string name() const = 0;
    virtual bool isMock() const = 0;
    virtual ProviderCapabilities capabilities() const = 0;
    virtual StructuredResponse send(const StructuredRequest& req) = 0;  // never throws
    virtual void cancel() {}
    // MG-832 (R6-256): the cancel was consumed by the request it stopped (or refused); the next request may be sent.
    // Decorators forward it to their inner provider; adapters clear their own cancel flag. Never sends anything.
    virtual void resetCancel() {}
    // MG-4314: the refusal that send() is sure to give before anything leaves or is booked (a text that is too long, raw
    // media), or nothing. Budgets, consent questions and call records outside the privacy step ask this first. Decorators
    // forward it to their inner provider. It sends, books and changes nothing; nothing also means "not known here".
    virtual std::optional<ProviderFailure> refusalBeforeSend(const StructuredRequest&) const { return std::nullopt; }
    // MG-4822: how long the attempt now in send() is still held back on this computer because the provider asked for a pause after
    // too many requests, in milliseconds. Above 0: nothing of this attempt has left. 0: it isn't held, or not known here.
    // Thread-safe, unlike send().
    virtual std::int64_t waitBeforeSendMs() const { return 0; }
    // MG-4822: how long a send() called now would first be held back for such a pause, in milliseconds. 0: not at all, not known here,
    // or send() would refuse at once (the pause is too long, or no request is left). A caller that waits this out before it stores the
    // request leaves no record of a request that never left. Sends nothing; thread-safe.
    virtual std::int64_t pauseBeforeNextMs() const { return 0; }
    // MG-4315: true when the privacy layer of this chain shares the song's track names, by the setting its filter uses. Decorators
    // forward it. False, also when nobody knows: the song tools then name unusual tracks by their alias.
    virtual bool sharesTrackNames() const { return false; }
};
// MG-4749: a request may cost money: a real model that is not on this computer or that uses the person's account. A model on
// this computer and a stand-in are free.
bool mayCharge(const ModelProvider& p);
// MG-5292: the words of an answer for the person, as they came: its text (else that of a refused or cut-off answer), then each tool
// call with its name and input. Empty: no words arrived. The model's private reasoning is never in it.
std::string answerForThePerson(const StructuredResponse& r);
// MG-5293: adds one tool call to such words: its name, then its input as far as it came.
void addToolCallWords(std::string& words, std::string_view name, std::string_view input);

// MG-4338: refuses a request whose song has a private mark now, or that doesn't say what it holds. Nothing leaves and no layer
// inside it is asked, so a refusal costs nothing.
class PrivateGateProvider : public ModelProvider {
public:
    // `last` (MG-4749): the gate next to the connection. It also asks lastCheck, after consent and every change of key or account.
    explicit PrivateGateProvider(ModelProvider& inner, bool last = false) : inner_(inner), last_(last) {}
    ModelProvider& inner() const { return inner_; }  // for reading a provider's records; a request goes through send()
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
    std::optional<ProviderFailure> refusalBeforeSend(const StructuredRequest& req) const override { return inner_.refusalBeforeSend(req); }  // MG-4314
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }

private:
    ModelProvider& inner_;
    bool last_ = false;
};
// The refusal as a failure of the kind "refused by a rule" (failedBeforeSending: nothing was sent), or nothing.
std::optional<ProviderFailure> privateFailure(const SongContent& content);
// The same question for all words of a request: the instructions, each turn and what the tools answered (private.text).
std::optional<Error> privateWords(const StructuredRequest& req);

// Response skeleton carrying the provider identity and a failure.
StructuredResponse failedResponse(const ModelProvider& p, ProviderFailure f);  // with the usage that the failure names

// Always fails with kind Offline; never touches the network (FR-006).
class OfflineProvider : public ModelProvider {
public:
    std::string name() const override { return "offline"; }
    bool isMock() const override { return false; }
    ProviderCapabilities capabilities() const override { return offlineCapabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
};

// Scripted mock for protocol tests (FR-007): validates the request first, then returns scripted responses in
// order (repeating the last). isMock() is always true; identity fields are stamped on every response.
class ScriptedModelProvider : public ModelProvider {
public:
    ScriptedModelProvider(std::string name, ProviderCapabilities caps, std::vector<StructuredResponse> script);
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    StructuredResponse send(const StructuredRequest& req) override;
    void cancel() override { cancelled_ = true; }
    void resetCancel() override { cancelled_ = false; }  // MG-832
    int calls() const { return calls_; }
    const StructuredRequest& lastRequest() const { return last_; }

private:
    std::string name_;
    ProviderCapabilities caps_;
    std::vector<StructuredResponse> script_;
    int calls_ = 0;
    bool cancelled_ = false;
    StructuredRequest last_;
};

// Adapts a ModelProvider to the MG-061 PlanProvider interface so requestPlan/planWithFallback keep working.
class ModelPlanProvider : public PlanProvider {
public:
    // `content`: what the prompts of this provider hold of a song (MG-4338).
    ModelPlanProvider(ModelProvider& p, std::string model, int maxTokens, SongContent content);
    std::string name() const override { return p_.name(); }
    bool isMock() const override { return p_.isMock(); }
    ProviderResponse complete(const std::string& system, const std::string& user) override;
    const ProviderFailure& lastFailure() const { return lastFailure_; }

private:
    ModelProvider& p_;
    std::string model_;
    int maxTokens_;
    SongContent content_;
    ProviderFailure lastFailure_;
};

// Sends to `primary`; on failure tries `fallback` (if any). A fallback that declares remote access is refused
// before anything is sent (FR-010: no silent remote fallback).
StructuredResponse sendWithLocalFallback(ModelProvider& primary, ModelProvider* fallback, const StructuredRequest& req);

// planWithFallback over a contract provider; the report note names the failure kind on fallback (FR-009).
Result<SongPlan> planWithModelFallback(ModelProvider* provider, const std::string& prompt, int maxAttempts, std::uint64_t seed,
                                       FallbackReport* report = nullptr);

}  // namespace mg::ai
