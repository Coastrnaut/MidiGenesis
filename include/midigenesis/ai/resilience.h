#pragma once
// Provider resilience (MG-177). Pure C++20 in the composition core (no Qt, no network): typed failure advice,
// context-exhaustion detection, HTTP error classification for OpenAI-compatible servers, deterministic bounded
// backoff (used by the single MG-176 budget loop, so every retry is budget-checked and recorded) and a fallback
// that is local-only and always visible. Facts behind the defaults were verified on 2026-11-30
// (specs/177-mg-177-provider-resilience/research.md).
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// ---------------- retry policy and backoff ----------------
struct RetryPolicy {
    // Only kinds for which isAutoResendable() holds (rate limits); validateRetryPolicy refuses any other kind.
    std::vector<FailureKind> retryOn{FailureKind::RateLimited};
    int maxRetries = 2;          // 0..5
    int baseDelayMs = 500;       // 0..60 000
    int maxDelayMs = 8000;       // >= baseDelayMs, <= 3 600 000
    double jitter = 0.2;         // 0..1: the delay is scaled by a factor in [1 - jitter, 1]
    std::uint64_t seed = 0x4D47; // deterministic jitter (no security meaning)
    int maxRetryWaitMs = 60000;  // total retry waiting per call (0..3 600 000); a wait that would exceed it is not taken
    // MG-1363: an arm with no automatic resend (maxRetries 0) that also holds its next send: a 429 that is not retried
    // records its retry-after value on the attempt (AttemptRecord::armWaitMs, 0 without a header) and the next send on
    // the same budgeted provider waits until it has passed. Nothing is resent. Default off: nothing changes.
    bool holdNextAfterRateLimit = false;
};
// Owner rule (2026-12-03): the only failure resent automatically is a rate limit (429, not a spend limit), which the
// API documents as refused before processing. Server errors (500/502/503), overload (529), timeouts (408/504, client
// timeouts) and dropped connections may already have been processed and charged: they are never resent by themselves
// and go back to the caller, which holds them for the person (MG-341 decision, explicit retry).
bool isAutoResendable(FailureKind k);
// MG-2354: a failure after which the request may already have been processed and charged (pure; the caller decides
// whether it was sent). True for overload, server error, timeout, network (uncertain delivery included) and a
// cancellation, and for the stream-cut codes provider.stream_idle and stream.*; false for rate and spend limits and
// every other kind, and for a batch item that ended as batch.canceled or batch.expired. A sent request with such a failure is held for the person, never repeated by itself.
bool possiblyProcessed(const ProviderFailure& f);
// A batch item that was sent and that the provider reports as canceled or expired before it was processed: not held, yet its worst case
// stays booked (nobody has confirmed that it was free), so a text for the person names both.
bool sentButNotProcessed(std::string_view code);
// Ruling 589: Claude Code ended and nobody knows whether the request was processed and charged, whatever kind and state a record gives it.
// cli.uncertain: no result came (claude_cli_stream.cpp); cli.unknown_error: its error class is not known and no HTTP status came, so
// nothing shows that the service answered (the song factory's name for the same end, factory_run.cpp).
bool cliEndUnknown(std::string_view code);
// The text appended to a held failure's message.
inline constexpr const char* kHeldSuffix =
    " (held for you: it may have been processed and charged; it is sent again only if you choose to retry)";
RetryPolicy resilientRetryPolicy();                                 // the defaults above: rate limits with SDK backoff 0.5-8 s
RetryPolicy rateLimitOnlyPolicy(int maxRetries, int maxRetryWaitMs);  // MG-176 behaviour: 429 only, fixed 1 s without retry-after
Result<bool> validateRetryPolicy(const RetryPolicy& p);              // retry.invalid_policy
// Delay for retry n (0-based) without a retry-after: floor(min(cap, base * 2^n) * (1 - jitter * u_n)),
// u_n = (splitmix64(seed + n) >> 11) / 2^53.
std::int64_t backoffDelayMs(const RetryPolicy& p, int retryIndex);

struct RetryDecision {
    bool retry = false;
    std::int64_t waitMs = 0;
    std::string note;  // appended to the failure message when not retried (empty when the kind is simply not retryable)
};
// retriesSoFar: retries already made for this call; waitedMs: retry waits already spent in this call (the total may
// not exceed maxRetryWaitMs). A provider's retry-after wins over backoff; retryable=false (e.g. x-should-retry:
// false) and spend limits are never retried.
RetryDecision decideRetry(const RetryPolicy& p, const ProviderFailure& f, int retriesSoFar, std::int64_t waitedMs = 0);

// ---------------- typed failures ----------------
struct FailureAdvice {
    std::string title;
    std::string remediation;  // short, actionable; never contains keys or prompt text
    bool retryable = false;
    bool userAction = false;  // the user must change something (key, permission, limits, request size, provider choice)
};
FailureAdvice adviseFailure(const ProviderFailure& f);
// MG-1303: the failure's message for a window, followed for a billing refusal (402), an overload (529) and an empty answer (MG-1366) by what the person can do.
// Any other kind, and a stop of the program's own (keyring.*), gives the message alone. No full stop at the end.
std::string messageWithRemedy(const ProviderFailure& f);

// Keyword heuristic over a provider error message ("too long", "context length", "context window", "maximum context",
// "too many tokens"); documented as a heuristic because providers word this differently.
bool looksLikeContextExhaustion(std::string_view message);
// MG-5240: the words name the context length or window. Narrower than the heuristic above: "too long" alone may also mean the
// time a request took or the answer that was written, so it doesn't show that the model never ran.
bool namesContextLimit(std::string_view message);
// A successful-looking response the model stopped because its context window filled up becomes a typed
// context_exhausted failure (usage kept so the budget ledger still charges it).
// MG-1366: a reply that ends normally with no text and no tool call becomes kEmptyReplyCode, with its usage; nothing is sent again.
// Not when the request offered tools: a model may end its turn without a word after its tool calls did the work, and the tool loop
// and the caller judge that. A reply cut off after some text stays as it is; each caller refuses or continues it by its stop reason.
inline constexpr const char* kEmptyReplyCode = "response.empty";
StructuredResponse normalizeResponse(StructuredResponse r, bool toolsOffered = false);
// Classification of an HTTP error from status and the conventional error object {"error":{"message","type","code"}}.
ProviderFailure classifyHttpError(int status, std::string_view type, std::string_view code, std::string_view message, int retryAfterMs,
                                  std::optional<bool> shouldRetry);

// ---------------- fallback ----------------
struct FallbackNotice {
    bool usedFallback = false;
    std::string primaryProvider;
    std::string fallbackProvider;
    ProviderFailure primaryFailure;
    std::string text;  // human-readable, shown with the result
};
// Sends to `primary`; on failure (other than cancellation) asks `fallback`, which must not be remote: a remote
// fallback is refused before anything is sent (no silent remote fallback). The notice says what happened.
StructuredResponse sendWithVisibleFallback(ModelProvider& primary, ModelProvider* fallback, const StructuredRequest& req,
                                           FallbackNotice* notice = nullptr);

}  // namespace mg::ai
