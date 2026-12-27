# Contract: header pacing (MG-1369)

```cpp
// include/midigenesis/ai/rate_limit.h (mg_core)
struct RateLimitReading { ... };   // see data-model.md
// names are lower-case header names; nowUtcMs is used for absolute reset times when no `date` header is given.
std::optional<RateLimitReading> parseRateLimitHeaders(const std::map<std::string, std::string>& headers,
                                                      std::int64_t nowUtcMs);
```

Behaviour in `BudgetedProvider::sendOnce` when `limits_.paceFromHeaders`:
1. Before each send: the wait is `max(local pace wait, requests wait, tokens wait)`, where the requests wait is the time to reset when
   requestsRemaining == 0 and the tokens wait is the time to reset when tokensRemaining < worst case; 0 otherwise.
2. wait > `maxRetryWaitMs` or beyond `maxDurationMs` → `budget.pace_header`, not sent.
3. Otherwise sleep on the `BudgetClock` (cancellable, `budget.cancelled`), then record `waitBeforeMs` and `paceSource`.
4. After the response: store the reading (if any) with its receipt time.
5. A `RateLimited` failure is returned at once: no retry, no key switch.

Ledger summary line gains ` pace=<ms>(<source>)` only when `paceSource` is non-empty.
With `paceFromHeaders == false`: no header is read by the budget layer, no field is written, bytes unchanged.
