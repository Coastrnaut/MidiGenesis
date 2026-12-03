# MG-372 Retry policy: research notes

Round 3 research note. Sources S740-S742, read live on 2026-12-01 as read-only page fetches (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused: S556 (idempotency keys; MG-340/341) and the
MG-493 note `mg-493-provider-failover-policy.md` (pause rule).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S740 | Claude API errors | HTTP errors; Retries | Status meanings (400 also for self-set spend limits, 429 incl. spend cap, 500 with x-should-retry, 504, 529); the SDK retries 408/409/429/>=500 and timeouts up to twice. | Keep the three-attempt bound for clear server faults, but pause 429/spend/529 and ask about timeouts. | SDK default retry set; no retries at all. | `retry_policy_check` classification; scenario 503/500/429/529/spend/timeout. |
| S741 | RFC 9110 | 9.2.2 Idempotent Methods | Do not automatically retry a non-idempotent request unless it is known not to have been applied. | A model POST may have been processed and billed: only provably unsent or server-refused requests are retried automatically. | Treat timeouts as safe to retry. | Scenario: timeout after dispatch sends once and needs the person (acknowledged if billable). |
| S742 | Timeouts, retries, and backoff with jitter | Retries; amplification; idempotency | Retries add load under overload; layered retries multiply; retry at one point with a cap. | One durable retry point, automatic maximum 3, hard maximum 6, each attempt reserved and recorded. | Token bucket or circuit breaker. | Scenario: persistent 500 -> exactly 3 sends; explicit retries stop at 6. |

Design notes: the classification reuses the MG-493 `decideFailover` rule for pauses (one source of truth) and the
MG-485 `failedBeforeSending` rule for refusals that cost nothing. Only a failed host-name lookup counts as transient
and unsent; a generic "unreachable" network error may happen after bytes left and is ambiguous. Every retry is a new
journal attempt linked through `retry_of`; attempt numbers are derived from those links, so they survive restart.

Limitations: the policy never waits; backoff timing for granted retries remains the caller's (the MG-177
`backoffDelayMs` computation is available). Whether a provider bills a request that timed out or failed with 5xx is not
documented, so accounting stays conservative (reservation charged unless usage is reported or the request was
provably unsent). Mock providers only; no real provider was contacted; no human evaluation.
