// MG-177 provider resilience: advice, context exhaustion, HTTP error classification, deterministic backoff and a
// visible local-only fallback. Core module: no Qt, no network.
#include "midigenesis/ai/resilience.h"

#include "midigenesis/ai/privacy.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace mg::ai {

namespace {
std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    std::uint64_t z = x;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}
std::string clip(std::string_view s, std::size_t n = 300) { return s.size() > n ? std::string(s.substr(0, n)) + "..." : std::string(s); }
std::string seconds(std::int64_t ms) { return std::to_string((ms + 999) / 1000) + " s"; }
bool contains(const std::vector<FailureKind>& v, FailureKind k) { return std::find(v.begin(), v.end(), k) != v.end(); }
}  // namespace

// ---------------- retry policy ----------------
bool isAutoResendable(FailureKind k) { return k == FailureKind::RateLimited; }

// MG-2354 resend rule (replaces the wording of MG-177 FR-006):
//   rate limit (429, not a spend limit)            repeated within the policy bound    not held
//   refused before sending                         not repeated here                   not held
//   spend limit                                    no                                  not held
//   529, 5xx, timeout, network after sending,
//   uncertain delivery, stream cut, cancel after   never                               held
//   batch item canceled or expired (by its code)   no: it was not processed            not held
//   authentication, permission, not found, invalid, refusal, malformed, context exhausted: no, not held
bool sentButNotProcessed(std::string_view code) { return code == "batch.canceled" || code == "batch.expired"; }
bool cliEndUnknown(std::string_view code) { return code == "cli.uncertain" || code == "cli.unknown_error"; }

bool possiblyProcessed(const ProviderFailure& f) {
    if (sentButNotProcessed(f.code)) return false;
    if (f.kind == FailureKind::RateLimited || f.kind == FailureKind::SpendLimit) return false;
    if (f.code == "provider.stream_idle" || f.code.rfind("stream.", 0) == 0) return true;
    switch (f.kind) {
        case FailureKind::Overloaded:
        case FailureKind::ServerError:
        case FailureKind::Timeout:
        case FailureKind::Network:
        case FailureKind::Cancelled:
            return true;
        default:
            return false;
    }
}

RetryPolicy resilientRetryPolicy() { return RetryPolicy{}; }

RetryPolicy rateLimitOnlyPolicy(int maxRetries, int maxRetryWaitMs) {
    RetryPolicy p;
    p.retryOn = {FailureKind::RateLimited};
    p.maxRetries = maxRetries;
    p.baseDelayMs = 1000;
    p.maxDelayMs = 1000;
    p.jitter = 0;
    p.maxRetryWaitMs = maxRetryWaitMs;
    return p;
}

Result<bool> validateRetryPolicy(const RetryPolicy& p) {
    auto bad = [](const std::string& m) { return Result<bool>::fail("retry.invalid_policy", m); };
    if (p.maxRetries < 0 || p.maxRetries > 5) return bad("retries must be 0..5");
    if (p.baseDelayMs < 0 || p.baseDelayMs > 60000) return bad("the base delay must be 0..60000 ms");
    if (p.maxDelayMs < p.baseDelayMs || p.maxDelayMs > 3600000) return bad("the maximum delay must be >= the base delay and <= 3600000 ms");
    if (!std::isfinite(p.jitter) || p.jitter < 0 || p.jitter > 1) return bad("jitter must be 0..1");
    if (p.maxRetryWaitMs < 0 || p.maxRetryWaitMs > 3600000) return bad("the maximum retry wait must be 0..3600000 ms");
    for (auto k : p.retryOn)
        if (!isAutoResendable(k))
            return bad("only rate limits are resent automatically; " + failureKindName(k) +
                       " may already have been processed and is held for you instead");
    return true;
}

std::int64_t backoffDelayMs(const RetryPolicy& p, int retryIndex) {
    const int n = std::clamp(retryIndex, 0, 30);
    const double raw = std::min<double>(p.maxDelayMs, static_cast<double>(p.baseDelayMs) * std::pow(2.0, n));
    const double u = static_cast<double>(splitmix64(p.seed + static_cast<std::uint64_t>(n)) >> 11) * 0x1.0p-53;
    return static_cast<std::int64_t>(std::floor(raw * (1.0 - p.jitter * u)));
}

RetryDecision decideRetry(const RetryPolicy& p, const ProviderFailure& f, int retriesSoFar, std::int64_t waitedMs) {
    RetryDecision d;
    // Owner rule: never resend an uncertain outcome, even if a caller-built policy lists its kind.
    if (f.kind == FailureKind::None || !isAutoResendable(f.kind) || !contains(p.retryOn, f.kind)) return d;
    if (!f.retryable) {
        d.note = " (the provider said not to retry; not retried)";
        return d;
    }
    if (retriesSoFar >= p.maxRetries) {
        d.note = std::string(" (") + (f.kind == FailureKind::RateLimited ? "rate-limit retries: " : "retries: ") + std::to_string(retriesSoFar) +
                 " of max " + std::to_string(p.maxRetries) + ")";
        return d;
    }
    const bool asked = f.retryAfterMs >= 0;
    const std::int64_t wait = asked ? f.retryAfterMs : backoffDelayMs(p, retriesSoFar);
    if (wait > p.maxRetryWaitMs) {
        d.note = std::string(" (") + (asked ? "the provider asked to wait " : "a backoff wait of ") + seconds(wait) + ", above the maximum of " +
                 seconds(p.maxRetryWaitMs) + "; not retried)";
        return d;
    }
    if (waitedMs + wait > p.maxRetryWaitMs) {
        d.note = " (waiting another " + seconds(wait) + " would exceed the maximum total retry wait of " + seconds(p.maxRetryWaitMs) +
                 " for this request; not retried)";
        return d;
    }
    d.retry = true;
    d.waitMs = wait;
    return d;
}

// ---------------- typed failures ----------------
FailureAdvice adviseFailure(const ProviderFailure& f) {
    FailureAdvice a;
    a.retryable = f.retryable;
    if (f.code == "response.truncated") {  // MG-178
        a.title = "Answer cut off";
        // MG-1293: no cause asserted here; the failure message carries the reasoning share only when it was reported.
        a.remediation = "The output limit was used up before any answer: raise the output limit. The message says how many "
                        "output tokens were reasoning tokens when the provider reported it.";
        a.userAction = true;
        return a;
    }
    if (f.code == kEmptyReplyCode) {  // MG-1366
        a.title = "No answer";
        a.remediation = "The request may cost something all the same. MidiGenesis does not resend it by itself. Send it again yourself, or choose another model.";
        a.userAction = true;
        return a;
    }
    if (f.code == kPrivacyTextTooLong) {  // MG-4314: refused on this computer; no provider or address is at fault
        a.title = "Text too long";
        a.remediation = "Nothing was sent. Choose fewer tracks or bars, or write a shorter text.";
        a.userAction = true;
        return a;
    }
    auto set = [&](const char* title, const char* fix, bool user) {
        a.title = title;
        a.remediation = fix;
        a.userAction = user;
    };
    switch (f.kind) {
        case FailureKind::None: set("No failure", "Nothing to do.", false); break;
        case FailureKind::Offline: set("Offline", "Network use is off. Enable a provider in the provider settings to use it; the offline engines keep working.", true); break;
        case FailureKind::PolicyRefused: set("Destination not allowed", "The networking policy refused this endpoint. Check the provider address and the allowlist in the provider settings.", true); break;
        case FailureKind::ConsentRequired: set("Consent needed", "Allow network use for this destination and model first; nothing was sent.", true); break;
        case FailureKind::CredentialMissing: set("No API key", "Store an API key for this provider in the provider settings (Windows Credential Manager).", true); break;
        case FailureKind::InvalidRequest: set("Request rejected", "The provider rejected the request. Check the model id and settings; if it persists, report the request id.", true); break;
        case FailureKind::Authentication: set("API key rejected", "The provider did not accept the API key. Re-enter a valid key in the provider settings.", true); break;
        case FailureKind::Permission: set("Not permitted", "The key has no access to this model or resource. Check the account or workspace permissions or choose another model.", true); break;
        case FailureKind::NotFound: set("Not found", "The model or endpoint was not found. Check the model id and the provider address.", true); break;
        case FailureKind::RateLimited: set("Rate limited", "The provider is limiting requests. Try again later or lower the pace.", false); break;
        case FailureKind::SpendLimit: set("Spend limit reached", "The provider refused the request because the credit is used up or a spend limit is reached. Add credit or raise the limit in the provider's console; "
                                        "sending again before that does not help. MidiGenesis does not resend the request by itself.", true); break;
        case FailureKind::Overloaded: set("Provider overloaded", "The provider is temporarily overloaded. MidiGenesis does not resend the request by itself; try again later or use the offline engines.", false); break;
        case FailureKind::ServerError: set("Provider error", "The provider had an internal error and may already have processed the request, so MidiGenesis does not resend it by itself. Retry it yourself if you accept a possible second charge.", false); break;
        case FailureKind::Timeout: set("Timed out", "The provider did not answer in time and may already have processed the request; it is not resent by itself. Retry it yourself, raise the timeout or shorten the request.", false); break;
        case FailureKind::Cancelled: set("Cancelled", "The request was cancelled; nothing more is sent.", false); break;
        case FailureKind::Network: set("Connection failed", "The provider could not be reached. Check that the server is running (for a local server) or the connection.", false); break;
        case FailureKind::MalformedResponse: set("Unreadable answer", "The provider's answer was not valid or not in the expected shape. Try again or choose another model.", false); break;
        case FailureKind::Refusal: set("Model declined", "The model declined this request. Rephrase the request; the offline engines remain available.", true); break;
        case FailureKind::Unsupported: set("Not supported", "This provider does not support the requested feature (tools, structured output or system prompt).", true); break;
        case FailureKind::RemoteFallbackRefused: set("Remote fallback refused", "A remote provider is never used as a silent fallback; choose it explicitly instead.", true); break;
        case FailureKind::LimitExceeded: set("Limit reached", "A session limit (requests, tokens, cost or time) would be exceeded; raise the limit or approve this request.", true); break;
        case FailureKind::ContextExhausted: set("Context full", "The request is too long for the model's context window: shorten the request or the score context, or choose a model with a larger context.", true); break;
    }
    return a;
}

std::string messageWithRemedy(const ProviderFailure& f) {
    const bool remedy = (f.kind == FailureKind::SpendLimit || f.kind == FailureKind::Overloaded) && f.code.rfind("keyring.", 0) != 0;
    if (!remedy && f.code != kEmptyReplyCode) return f.message;
    std::string text = f.message;
    const auto cut = [&text] {
        while (!text.empty() && (text.back() == '.' || text.back() == ' ')) text.pop_back();
    };
    cut();
    if (!text.empty()) text += ". ";
    text += adviseFailure(f).remediation;
    cut();
    return text;
}

bool looksLikeContextExhaustion(std::string_view message) {
    const std::string m = lower(message);
    for (const char* k : {"too long", "context length", "context_length", "context window", "maximum context", "too many tokens"})
        if (m.find(k) != std::string::npos) return true;
    return false;
}

StructuredResponse normalizeResponse(StructuredResponse r, bool toolsOffered) {
    if (r.ok && r.stopReason == StopReason::ContextWindowExceeded) {
        r.ok = false;
        r.refusedText = answerForThePerson(r);  // MG-4260 FR-033, MG-5293: the part that came is shown, never used
        r.text.clear();
        r.toolCalls.clear();
        r.failure = makeFailure(FailureKind::ContextExhausted, "context.exhausted",
                                "the conversation filled the model's context window and the answer was cut off");
    }
    // MG-178: the output limit was reached before any answer: a typed truncation, not a parse error. Usage stays for the
    // budget ledger. MG-1293: the message states the reasoning share only when the provider reported it, and otherwise
    // says it is not known (no cause asserted).
    if (r.ok && r.stopReason == StopReason::MaxTokens && r.text.find_first_not_of(" \t\r\n") == std::string::npos && r.toolCalls.empty()) {
        r.ok = false;
        r.text.clear();
        std::string msg = "the output limit was reached before any answer was produced";
        if (!r.usage.reported)
            msg += "; the provider did not report its token counts";
        else if (r.usage.reasoningReported)
            msg += ": " + std::to_string(r.usage.reasoningTokens) + " of the " + std::to_string(r.usage.outputTokens) +
                   " output tokens were reasoning tokens";
        else
            msg += " (" + std::to_string(r.usage.outputTokens) +
                   " output tokens); the provider did not report how many were reasoning tokens";
        r.failure = makeFailure(FailureKind::LimitExceeded, "response.truncated", msg + "; raise the output limit",
                                200);  // an exchange took place (the budget charges its usage)
    }
    const bool ended = r.stopReason == StopReason::EndTurn || r.stopReason == StopReason::StopSequence || r.stopReason == StopReason::None;
    if (r.ok && !toolsOffered && ended && r.toolCalls.empty() && r.text.find_first_not_of(" \t\r\n") == std::string::npos) {  // MG-1366
        r.ok = false;
        r.text.clear();
        r.failure = makeFailure(FailureKind::MalformedResponse, kEmptyReplyCode, "the model sent no answer", 200);  // an exchange took place
    }
    return r;
}

bool namesContextLimit(std::string_view message) {
    const std::string m = lower(message);
    for (const char* words : {"context length", "context_length", "context window", "maximum context"})
        if (m.find(words) != std::string::npos) return true;
    return false;
}

ProviderFailure classifyHttpError(int status, std::string_view type, std::string_view code, std::string_view message, int retryAfterMs,
                                  std::optional<bool> shouldRetry) {
    FailureKind kind = failureKindForHttpStatus(status);
    std::string fcode = !code.empty() ? "openai." + std::string(code) : !type.empty() ? "openai." + std::string(type) : "http." + std::to_string(status);
    if (type == "overloaded_error") kind = FailureKind::Overloaded;
    if (type == "rate_limit_error") kind = FailureKind::RateLimited;
    const bool clientError = status == 400 || status == 413 || status == 422;
    if (lower(message).rfind("you have reached your specified", 0) == 0) kind = FailureKind::SpendLimit;
    else if (code == "context_length_exceeded" || (clientError && looksLikeContextExhaustion(message))) {
        kind = FailureKind::ContextExhausted;
        fcode = "context.exhausted";
    }
    std::string text = "HTTP " + std::to_string(status);
    if (!message.empty()) text += ": " + clip(message);
    auto f = makeFailure(kind, fcode, text, status, kind == FailureKind::SpendLimit ? -1 : retryAfterMs);
    if (shouldRetry && kind != FailureKind::SpendLimit && isRetryable(kind)) f.retryable = *shouldRetry;
    f.knownFree = status == 400 && (code == "context_length_exceeded" || namesContextLimit(message));  // MG-5240
    return f;
}

// ---------------- fallback ----------------
StructuredResponse sendWithVisibleFallback(ModelProvider& primary, ModelProvider* fallback, const StructuredRequest& req, FallbackNotice* notice) {
    FallbackNotice n;
    n.primaryProvider = primary.name();
    if (fallback && fallback->capabilities().remote) {
        n.fallbackProvider = fallback->name();
        n.text = "fallback " + fallback->name() + " refused: a remote provider is never used as a fallback; nothing was sent";
        if (notice) *notice = n;
        return failedResponse(primary, makeFailure(FailureKind::RemoteFallbackRefused, "fallback.remote",
                                                   "a remote provider cannot be used as a fallback; choose it explicitly instead"));
    }
    auto r = primary.send(req);
    if (r.ok || !fallback) {
        if (notice) *notice = n;
        return r;
    }
    n.primaryFailure = r.failure;
    if (r.failure.kind == FailureKind::Cancelled) {
        n.text = "cancelled; no fallback";
        if (notice) *notice = n;
        return r;
    }
    n.fallbackProvider = fallback->name();
    auto fr = fallback->send(req);
    n.usedFallback = true;
    n.text = n.primaryProvider + " failed (" + failureKindName(r.failure.kind) + ": " + r.failure.code + "); answered by " + n.fallbackProvider +
             (fr.ok ? "" : " (which also failed: " + failureKindName(fr.failure.kind) + ")");
    if (notice) *notice = n;
    return fr;
}

}  // namespace mg::ai
