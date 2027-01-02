// MG-167 provider contract: offline and scripted providers, request/response validation, failure taxonomy.
#include "midigenesis/ai/provider.h"

#include "midigenesis/ai/budget.h"  // MG-4051: failedBeforeSending

#include <set>

namespace mg::ai {

std::optional<ProviderFailure> refusedAtLast(const StructuredRequest& req) {
    if (const Status st = req.lastCheck ? req.lastCheck() : okStatus(); !st.ok())
        return makeFailure(FailureKind::PolicyRefused, st.error().code, st.error().message);
    return std::nullopt;
}

std::optional<ProviderFailure> refusedKey(const StructuredRequest& req, const std::string& key) {
    if (const Status st = req.keyCheck ? req.keyCheck(key) : okStatus(); !st.ok())
        return makeFailure(FailureKind::PolicyRefused, st.error().code, st.error().message);
    return std::nullopt;
}

std::string providerKindName(ProviderKind k) {
    switch (k) {
        case ProviderKind::LocalCompatible: return "local-compatible";
        case ProviderKind::Claude: return "claude";
        case ProviderKind::Mock: return "mock";
        default: return "offline";
    }
}

ProviderCapabilities offlineCapabilities() { return {}; }

ProviderCapabilities localCompatibleCapabilities(bool remote) {
    ProviderCapabilities c;
    c.kind = ProviderKind::LocalCompatible;
    c.remote = remote;
    c.toolUse = true;
    c.structuredOutput = true;
    c.systemPrompt = true;
    c.requiresConsent = remote;
    return c;
}

ProviderCapabilities claudeCapabilities() {
    ProviderCapabilities c;
    c.kind = ProviderKind::Claude;
    c.remote = true;
    c.toolUse = true;
    c.structuredOutput = true;
    c.systemPrompt = true;
    c.requiresCredential = true;
    c.requiresConsent = true;
    return c;
}

bool mayCharge(const ModelProvider& p) {
    const auto c = p.capabilities();
    return !p.isMock() && (c.remote || c.requiresCredential || c.kind == ProviderKind::Claude);
}

std::string answerForThePerson(const StructuredResponse& r) {
    std::string out = r.text.empty() ? r.refusedText : r.text;
    for (const auto& call : r.toolCalls) addToolCallWords(out, call.name, call.input.dump());
    return out;
}

void addToolCallWords(std::string& words, std::string_view name, std::string_view input) {
    if (!words.empty()) words += "\n\n";
    words.append(name).append("\n").append(input);
}

StopReason parseStopReason(std::string_view v) {
    if (v.empty()) return StopReason::None;
    if (v == "end_turn") return StopReason::EndTurn;
    if (v == "max_tokens") return StopReason::MaxTokens;
    if (v == "stop_sequence") return StopReason::StopSequence;
    if (v == "tool_use") return StopReason::ToolUse;
    if (v == "pause_turn") return StopReason::PauseTurn;
    if (v == "refusal") return StopReason::Refusal;
    if (v == "model_context_window_exceeded") return StopReason::ContextWindowExceeded;
    return StopReason::Unknown;  // new values may appear within an API version
}

StopReason stopReasonFromFinishReason(std::string_view v) {
    if (v.empty()) return StopReason::None;
    if (v == "stop") return StopReason::EndTurn;
    if (v == "length") return StopReason::MaxTokens;
    if (v == "tool_calls" || v == "function_call") return StopReason::ToolUse;
    if (v == "content_filter") return StopReason::Refusal;
    return StopReason::Unknown;
}

std::string stopReasonName(StopReason r) {
    switch (r) {
        case StopReason::EndTurn: return "end_turn";
        case StopReason::MaxTokens: return "max_tokens";
        case StopReason::StopSequence: return "stop_sequence";
        case StopReason::ToolUse: return "tool_use";
        case StopReason::PauseTurn: return "pause_turn";
        case StopReason::Refusal: return "refusal";
        case StopReason::ContextWindowExceeded: return "model_context_window_exceeded";
        case StopReason::Unknown: return "unknown";
        default: return "none";
    }
}

std::string failureKindName(FailureKind k) {
    switch (k) {
        case FailureKind::Offline: return "offline";
        case FailureKind::PolicyRefused: return "policy_refused";
        case FailureKind::ConsentRequired: return "consent_required";
        case FailureKind::CredentialMissing: return "credential_missing";
        case FailureKind::InvalidRequest: return "invalid_request";
        case FailureKind::Authentication: return "authentication";
        case FailureKind::Permission: return "permission";
        case FailureKind::NotFound: return "not_found";
        case FailureKind::RateLimited: return "rate_limited";
        case FailureKind::SpendLimit: return "spend_limit";
        case FailureKind::Overloaded: return "overloaded";
        case FailureKind::ServerError: return "server_error";
        case FailureKind::Timeout: return "timeout";
        case FailureKind::Cancelled: return "cancelled";
        case FailureKind::Network: return "network";
        case FailureKind::MalformedResponse: return "malformed_response";
        case FailureKind::Refusal: return "refusal";
        case FailureKind::Unsupported: return "unsupported";
        case FailureKind::RemoteFallbackRefused: return "remote_fallback_refused";
        case FailureKind::LimitExceeded: return "limit_exceeded";
        case FailureKind::ContextExhausted: return "context_exhausted";
        default: return "none";
    }
}

std::optional<FailureKind> failureKindFromName(std::string_view name) {
    using K = FailureKind;
    for (K k : {K::None, K::Offline, K::PolicyRefused, K::ConsentRequired, K::CredentialMissing, K::InvalidRequest, K::Authentication,
                K::Permission, K::NotFound, K::RateLimited, K::SpendLimit, K::Overloaded, K::ServerError, K::Timeout, K::Cancelled,
                K::Network, K::MalformedResponse, K::Refusal, K::Unsupported, K::RemoteFallbackRefused, K::LimitExceeded, K::ContextExhausted})
        if (failureKindName(k) == name) return k;
    return std::nullopt;
}

bool isRetryable(FailureKind k) {
    return k == FailureKind::RateLimited || k == FailureKind::Overloaded || k == FailureKind::ServerError || k == FailureKind::Timeout ||
           k == FailureKind::Network;
}

FailureKind failureKindForHttpStatus(int s) {
    switch (s) {
        case 401: return FailureKind::Authentication;
        case 402: return FailureKind::SpendLimit;  // billing_error
        case 403: return FailureKind::Permission;
        case 404: return FailureKind::NotFound;
        case 408: return FailureKind::Timeout;
        case 429: return FailureKind::RateLimited;
        case 504: return FailureKind::Timeout;
        case 529: return FailureKind::Overloaded;
        default: break;
    }
    if (s >= 500) return FailureKind::ServerError;
    if (s >= 400) return FailureKind::InvalidRequest;
    return FailureKind::MalformedResponse;  // a non-error status reported as a failure is unexpected
}

ProviderFailure makeFailure(FailureKind kind, std::string code, std::string message, int httpStatus, int retryAfterMs) {
    ProviderFailure f;
    f.kind = kind;
    f.code = std::move(code);
    f.message = std::move(message);
    f.httpStatus = httpStatus;
    f.retryable = isRetryable(kind);
    f.retryAfterMs = retryAfterMs;
    return f;
}

std::string describeFailure(const ProviderFailure& f) {
    if (f.kind == FailureKind::None) return {};
    return "[" + failureKindName(f.kind) + "] " + f.code + ": " + f.message;
}

namespace {
bool validToolName(const std::string& n) {
    if (n.empty() || n.size() > 64) return false;
    for (char ch : n)
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) return false;
    return true;
}
}  // namespace

std::optional<ProviderFailure> validateRequest(const StructuredRequest& r, const ProviderCapabilities& c) {
    auto invalid = [](const std::string& m) { return makeFailure(FailureKind::InvalidRequest, "request.invalid", m); };
    auto unsupported = [](const std::string& m) { return makeFailure(FailureKind::Unsupported, "request.unsupported", m); };
    if (r.turns.empty()) return invalid("the request has no conversation turns");
    if (r.maxTokens <= 0) return invalid("maximum output tokens must be positive");
    if (r.turns.front().role != "user") return invalid("the first turn must be a user turn");
    for (const auto& t : r.turns)
        if (t.role != "user" && t.role != "assistant") return invalid("turn roles must be user or assistant");
    // MG-174: tool calls only in assistant turns; every call answered (same ids) by the immediately following user turn.
    for (std::size_t i = 0; i < r.turns.size(); ++i) {
        const auto& t = r.turns[i];
        if (t.role == "user" && !t.toolCalls.empty()) return invalid("user turns cannot carry tool calls");
        if (t.role == "assistant" && !t.toolResults.empty()) return invalid("assistant turns cannot carry tool results");
        if (t.role == "user" && !t.toolResults.empty()) {
            if (i == 0 || r.turns[i - 1].role != "assistant" || r.turns[i - 1].toolCalls.empty())
                return invalid("tool results must follow an assistant turn with tool calls");
        }
        if (t.role == "assistant" && !t.toolCalls.empty()) {
            if (i + 1 >= r.turns.size()) return invalid("every tool call needs a tool result in the next user turn");
            const auto& next = r.turns[i + 1];
            if (next.toolResults.size() != t.toolCalls.size()) return invalid("every tool call needs exactly one tool result");
            std::set<std::string> callIds, resultIds;
            for (const auto& call : t.toolCalls) callIds.insert(call.id);
            for (const auto& res : next.toolResults) resultIds.insert(res.toolUseId);
            if (callIds != resultIds || callIds.size() != t.toolCalls.size()) return invalid("tool result ids must match the tool call ids");
        }
    }
    std::set<std::string> names;
    for (const auto& t : r.tools) {
        if (!validToolName(t.name)) return invalid("tool names must match [A-Za-z0-9_-]{1,64}");
        if (!t.inputSchema.isObject()) return invalid("tool input schemas must be JSON objects");
        if (!names.insert(t.name).second) return invalid("duplicate tool name");
    }
    if (r.outputSchema && !r.outputSchema->isObject()) return invalid("the output schema must be a JSON object");
    // Declared capabilities (fix 2026-12-03): the adapter's own statement, never measured by a probe request.
    if (!r.tools.empty() && !c.toolUse) return unsupported("this provider does not declare tool use support");
    if (r.outputSchema && !c.structuredOutput) return unsupported("this provider does not declare structured output support");
    if (r.grammar && (!c.grammarConstrained || r.grammar->format != (c.grammarFormat.empty() ? "iso-14977-ebnf" : c.grammarFormat)))  // MG-1254
        return unsupported("this provider does not accept a decoding grammar of format " + r.grammar->format);
    if (!r.system.empty() && !c.systemPrompt && c.kind != ProviderKind::Offline)
        return unsupported("this provider does not declare system prompt support");
    if (c.maxOutputTokens > 0 && r.maxTokens > c.maxOutputTokens) return invalid("maximum output tokens exceed the provider limit");
    return std::nullopt;
}

std::optional<ProviderFailure> validateToolCalls(const std::vector<ToolCall>& calls) {
    std::set<std::string> ids;
    for (const auto& tc : calls) {
        if (tc.id.empty() || tc.name.empty()) return makeFailure(FailureKind::MalformedResponse, "response.tool_call", "tool call without id or name");
        if (!tc.input.isObject()) return makeFailure(FailureKind::MalformedResponse, "response.tool_call", "tool call input is not a JSON object");
        if (!ids.insert(tc.id).second) return makeFailure(FailureKind::MalformedResponse, "response.tool_call", "duplicate tool call id");
    }
    return std::nullopt;
}

StructuredResponse failedResponse(const ModelProvider& p, ProviderFailure f) {
    StructuredResponse r;
    r.ok = false;
    r.providerName = p.name();
    r.providerKind = p.capabilities().kind;
    r.isMock = p.isMock();
    r.usage = f.usage;
    r.failure = std::move(f);
    return r;
}

StructuredResponse OfflineProvider::send(const StructuredRequest&) {
    return failedResponse(*this, makeFailure(FailureKind::Offline, "provider.offline", "no model provider is enabled; MidiGenesis works offline"));
}

ScriptedModelProvider::ScriptedModelProvider(std::string name, ProviderCapabilities caps, std::vector<StructuredResponse> script)
    : name_(std::move(name)), caps_(caps), script_(std::move(script)) {}

StructuredResponse ScriptedModelProvider::send(const StructuredRequest& req) {
    if (auto f = validateRequest(req, caps_)) return failedResponse(*this, *f);
    if (cancelled_) return failedResponse(*this, makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled before request"));
    last_ = req;
    StructuredResponse r = script_.empty() ? StructuredResponse{} : script_[std::min<std::size_t>(static_cast<std::size_t>(calls_), script_.size() - 1)];
    ++calls_;
    if (script_.empty()) r.failure = makeFailure(FailureKind::MalformedResponse, "mock.empty_script", "mock has no scripted responses");
    if (r.failure.kind == FailureKind::None) {
        if (auto f = validateToolCalls(r.toolCalls)) r.failure = *f;
    }
    r.ok = r.failure.kind == FailureKind::None;
    if (!r.ok) {
        r.text.clear();
        r.toolCalls.clear();
    }
    r.providerName = name_;
    r.providerKind = caps_.kind;
    r.isMock = true;
    return r;
}

std::optional<ProviderFailure> privateFailure(const SongContent& content) {
    const auto no = privateRefusal(content);
    if (!no) return std::nullopt;
    return makeFailure(FailureKind::PolicyRefused, no->code, no->message);
}

std::optional<Error> privateWords(const StructuredRequest& req) {
    if (auto no = privateTextRefusal({req.system})) return no;
    for (const auto& turn : req.turns) {
        if (auto no = privateTextRefusal({turn.text})) return no;
        for (const auto& result : turn.toolResults)
            if (auto no = privateTextRefusal({result.content})) return no;
    }
    return std::nullopt;
}

StructuredResponse PrivateGateProvider::send(const StructuredRequest& req) {
    if (auto no = privateFailure(req.content)) return failedResponse(*this, std::move(*no));
    if (auto no = privateWords(req)) return failedResponse(*this, makeFailure(FailureKind::PolicyRefused, no->code, no->message));
    if (last_)
        if (auto no = refusedAtLast(req)) return failedResponse(*this, std::move(*no));
    return inner_.send(req);
}

ModelPlanProvider::ModelPlanProvider(ModelProvider& p, std::string model, int maxTokens, SongContent content)
    : p_(p), model_(std::move(model)), maxTokens_(maxTokens), content_(std::move(content)) {}

ProviderResponse ModelPlanProvider::complete(const std::string& system, const std::string& user) {
    StructuredRequest req;
    req.model = model_;
    req.content = content_;
    req.system = system;
    req.turns = {{"user", user}};
    req.maxTokens = maxTokens_;
    if (!p_.capabilities().systemPrompt) {  // fold the system text into the user turn for providers without one
        req.system.clear();
        req.turns.front().text = system + "\n\n" + user;
    }
    auto r = p_.send(req);
    lastFailure_ = r.failure;
    ProviderResponse out;
    out.ok = r.ok;
    out.text = r.text;
    out.model = r.model.empty() ? model_ : r.model;
    out.error = r.ok ? std::string() : describeFailure(r.failure);
    out.sent = r.ok || !failedBeforeSending(r.failure);  // MG-4051
    if (endsPlanWithoutFallback(r.failure.code)) {  // MG-4883, MG-4707
        out.locked = r.failure.message;
        out.lockedCode = r.failure.code;
    }
    return out;
}

StructuredResponse sendWithLocalFallback(ModelProvider& primary, ModelProvider* fallback, const StructuredRequest& req) {
    if (fallback && fallback->capabilities().remote)
        return failedResponse(primary, makeFailure(FailureKind::RemoteFallbackRefused, "fallback.remote",
                                                   "a remote provider cannot be used as a fallback; choose it explicitly instead"));
    auto r = primary.send(req);
    if (r.ok || !fallback || isPrivateRefusal(r.failure.code)) return r;  // MG-4338: private is private for every model
    return fallback->send(req);
}

Result<SongPlan> planWithModelFallback(ModelProvider* provider, const std::string& prompt, int maxAttempts, std::uint64_t seed,
                                       FallbackReport* report) {
    if (!provider) return planWithFallback(nullptr, prompt, maxAttempts, seed, report);
    const int cap = provider->capabilities().maxOutputTokens;
    ModelPlanProvider adapter(*provider, std::string(), cap > 0 ? cap : 4096, SongContent::noSong());  // the prompt is what the person typed
    return planWithFallback(&adapter, prompt, maxAttempts, seed, report);
}

bool validReasoningSetting(std::string_view value) {  // MG-625
    return value.empty() || value == "off" || value == "low" || value == "medium" || value == "high";
}

}  // namespace mg::ai
