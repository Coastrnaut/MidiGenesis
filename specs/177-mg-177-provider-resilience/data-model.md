# Data model: MG-177 Provider resilience

## FailureKind (extended)

Adds `ContextExhausted` (name `context_exhausted`, not retryable). All existing names unchanged.

## RetryPolicy

| Field | Default (resilient) | Default (MG-176 rate-limit-only) | Rule |
|---|---|---|---|
| retryOn | rate_limited, overloaded, server_error, timeout, network | rate_limited | subset of retryable kinds |
| maxRetries | 2 | limits.maxRateLimitRetries | 0..5 |
| baseDelayMs | 500 | 1000 | 0..60 000 |
| maxDelayMs | 8000 | 1000 | >= baseDelayMs, <= 3 600 000 |
| jitter | 0.2 | 0 | 0..1 |
| seed | 0x4D47 | 0x4D47 | any |
| maxRetryWaitMs | 60000 | limits.maxRetryWaitMs | 0..3 600 000; total retry waiting per call (T017) |

## RetryDecision

`retry` (bool), `waitMs`, `note` (appended to the failure message when not retried: provider said not
to retry / retries n of max m / asked to wait X s above maximum Y s).

## FailureAdvice

`title`, `remediation`, `retryable`, `userAction` (the user must change something: key, permission,
limits, request size).

## FallbackNotice

`usedFallback`, `primaryProvider`, `fallbackProvider`, `primaryFailure` (kind, code), `text`.
