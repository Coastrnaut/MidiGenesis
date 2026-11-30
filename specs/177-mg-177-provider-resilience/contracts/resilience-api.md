# Contract: resilience API (`include/midigenesis/ai/resilience.h`)

```cpp
namespace mg::ai {
struct RetryPolicy { std::vector<FailureKind> retryOn; int maxRetries = 2; int baseDelayMs = 500; int maxDelayMs = 8000;
                     double jitter = 0.2; std::uint64_t seed = 0x4D47; int maxRetryWaitMs = 60000; };
RetryPolicy resilientRetryPolicy();
RetryPolicy rateLimitOnlyPolicy(int maxRetries, int maxRetryWaitMs);   // MG-176 behaviour
Result<bool> validateRetryPolicy(const RetryPolicy& p);                // retry.invalid_policy
std::int64_t backoffDelayMs(const RetryPolicy& p, int retryIndex);     // without retry-after
struct RetryDecision { bool retry = false; std::int64_t waitMs = 0; std::string note; };
RetryDecision decideRetry(const RetryPolicy& p, const ProviderFailure& f, int retriesSoFar);

struct FailureAdvice { std::string title, remediation; bool retryable = false; bool userAction = false; };
FailureAdvice adviseFailure(const ProviderFailure& f);

bool looksLikeContextExhaustion(std::string_view message);
StructuredResponse normalizeResponse(StructuredResponse r);           // context-window stop -> failure
// OpenAI-compatible (and generic) HTTP error classification from status + error object fields.
ProviderFailure classifyHttpError(int status, std::string_view type, std::string_view code, std::string_view message,
                                  int retryAfterMs, std::optional<bool> shouldRetry);

struct FallbackNotice { bool usedFallback = false; std::string primaryProvider, fallbackProvider; ProviderFailure primaryFailure; std::string text; };
StructuredResponse sendWithVisibleFallback(ModelProvider& primary, ModelProvider* fallback, const StructuredRequest& req,
                                           FallbackNotice* notice = nullptr);
}
// budget.h addition
void BudgetedProvider::setRetryPolicy(RetryPolicy p);   // default rateLimitOnlyPolicy(limits)
```

## Codes

| Code | Kind | When |
|---|---|---|
| `context.exhausted` | context_exhausted | normalised stop reason / OpenAI `context_length_exceeded` |
| `claude.invalid_request_error` | context_exhausted or spend_limit | 400 with context keywords / spend-limit prefix |
| `openai.<code or type>` / `http.<status>` | per status | OpenAI-compatible error body |
| `fallback.remote` | remote_fallback_refused | remote fallback configured |
| `retry.invalid_policy` | invalid_request | policy out of range at send |
