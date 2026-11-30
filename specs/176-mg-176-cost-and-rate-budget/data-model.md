# Data model: MG-176 Cost and rate budget

All types live in `mg::ai` (core, Qt-free). Amounts are doubles in the user's currency label; token
counts are `std::int64_t`.

## ModelPrice

| Field | Type | Rule |
|---|---|---|
| model | string | non-empty exact model id as typed by the user |
| inputPerMTok, outputPerMTok | optional<double> | finite, >= 0; required for a known estimate |
| cacheWritePerMTok, cacheReadPerMTok | optional<double> | finite, >= 0; if absent while the usage has cache tokens -> estimate unknown |
| currency | string | label only (default "USD"), no conversion |

## PriceTable

Map model id -> ModelPrice; `set()` validates (`budget.price_invalid`), `find()` exact match.

## CostEstimate

`known`, `amount`, `currency`, `reason` (why unknown, or "estimate from user prices"). Never
`known=true` without all required prices.

## BudgetLimits

| Field | Default | Rule |
|---|---|---|
| maxRequests | 0 (unlimited) | >= 0 |
| maxInputTokens, maxOutputTokens, maxTotalTokens | 0 | >= 0 |
| maxCost | 0 | finite, >= 0 |
| maxDurationMs | 0 | >= 0, measured from the provider's construction |
| maxRateLimitRetries | 2 | 0..5 |
| maxRetryWaitMs | 60000 | 0..3 600 000 |
| requestsPerMinute | 0 | >= 0 |

## OverCapRequest (shown to the approver)

`dimension` (requests, input_tokens, output_tokens, total_tokens, cost, duration), `limit`, `used`,
`worstCase` (this attempt), `retryIndex`, `reason` (e.g. "cost unknown: no price for model x").

## AttemptRecord

`sequence` (1-based), `retryIndex` (0 = first try), `sent`, `model`, `usage` (TokenUsage),
`usageReported`, `chargedInput`, `chargedOutput` (what was added to totals), `cost` (CostEstimate),
`approvedOverCap`, `failureCode` (empty on success), `waitBeforeMs` (pace or retry wait).

## BudgetTotals

`attempts`, `requestsSent`, `inputTokens` (input + cache creation + cache read), `outputTokens`,
`cacheCreationTokens`, `cacheReadTokens`, `knownCost`, `unknownCostAttempts`, `currency`.

## State transitions per call

```text
preflight -> (refused: record not-sent, return limit_exceeded)
          -> pace wait -> (cancelled: record not-sent, return cancelled)
          -> send -> record -> ok: return
                           -> rate_limited & retryable & retries left & wait <= max -> wait -> preflight
                           -> otherwise: return failure
```
