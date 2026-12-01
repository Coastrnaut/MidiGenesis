# Data model: MG-372 Retry policy

No migration. Uses `attempts`, `request_journal` (`retry_of`, `provider_attempt_id`, `response_state`), `tasks`,
`events` (schema 0001/0005/0006).

## Failure classification (first matching row wins)

| Failure | Class | Proven unsent | Incomplete |
|---|---|---|---|
| kind cancelled | cancelled | per `failedBeforeSending` | no |
| kind rate_limited / spend_limit / overloaded (MG-493 `decideFailover` = pause) | paused | no | no |
| kind policy_refused, code `net.dns_failed`, http 0 | transient | yes | no |
| kind server_error, http 500/502/503 (or 0), `retryable` true | transient | no | no |
| kind server_error with `retryable` false (x-should-retry: false) | permanent | no | no |
| kind timeout, http 408 | transient | no | no |
| kind timeout, code `provider.stream_idle` or code starting `stream.` | ambiguous | no | yes |
| kind timeout (http 0 or 504), kind network | ambiguous | no | no |
| any other kind (authentication, permission, invalid_request, not_found, refusal, malformed_response, context_exhausted, unsupported, policy_refused, consent_required, credential_missing, offline, limit_exceeded, remote_fallback_refused, none) | permanent | per `failedBeforeSending` | no |

## Decision (attempt number n = 1 + predecessors; A = automatic maximum, H = hard maximum)

| Class | Action | Attempt state | Task status |
|---|---|---|---|
| transient, n < A, n < H | retry_now (successor intent) | failed | queued |
| transient, otherwise | exhausted | failed | failed |
| ambiguous | ask_person (MG-341 decision) | uncertain, or failed + response incomplete | uncertain |
| paused | pause (MG-493 choices) | failed | interrupted |
| permanent | fail | failed | failed |
| cancelled | stop | cancelled | cancelled |
| retry_now refused by the budget | budget_refused | failed | failed |

Usage written: the caller's usage, except proven-unsent failures: known, 0 tokens, cost 0.

Limits: A default 3, H default 6; 1 <= A <= H <= 10 (`ws.retry.limits`).

## Events (payload codes/ids only)

- `attempt.retry_decision` (subject attempt): attempt, task, class, action, attempt_number, max_automatic, max_attempts,
  code, http_status, proven_unsent, pause_reason (or null), retry_after_ms (display only).
- `attempt.retry_refused` (subject attempt): attempt, task, reason (`budget` | other journal code).
- Journal events unchanged: `attempt.intent` (with `retry_of`), `attempt.dispatched`, `attempt.resolved`.

## Explicit retries

| Latest attempt state | Path | Acknowledgement |
|---|---|---|
| failed, response complete (transient/permanent/exhausted/paused) | new intent `retry_of` | not needed |
| uncertain / failed + incomplete | MG-341 `resolve(Retry)` | required when billable |
| any, n >= H | refused `ws.retry.exhausted` | - |
| not the latest of its chain | refused `ws.retry.fork` | - |
| intent, dispatched, completed, cancelled | refused `ws.retry.state` | - |
