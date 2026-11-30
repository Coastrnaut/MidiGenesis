# Research: MG-176 Cost and rate budget

Official Anthropic documentation re-verified on **2026-11-30** (Markdown form of the platform docs;
living documents, re-verify at MG-181/MG-298). Register ids: S071 (errors; rate limits), S074 (pricing).

| Page | URL | Facts relied on (as read 2026-11-30) |
|---|---|---|
| Rate limits | https://platform.claude.com/docs/en/api/rate-limits.md | Two limit types: spend limits (maximum monthly cost) and rate limits (RPM, ITPM, OTPM per model class). Exceeding a rate limit returns a 429; "When the response has a `retry-after` header, wait that many seconds before retrying." Token bucket algorithm (capacity replenished continuously). Tier spend cap reached: HTTP 429, `error.type` `rate_limit_error`, "the response has no `retry-after` header. Retrying, including the SDK's automatic retries, fails until access resumes"; `error.details.error_code` is `enforced_spend_limit_reached`. A user-set spend limit returns HTTP 400 `invalid_request_error` whose message starts "You have reached your specified API usage limits" (or "...specified workspace API usage limits"). Ramp limits: 429 `rate_limit_error` with `error.details.error_code` `ramp_limit_exceeded`; wait at least `retry-after`. Response headers: `retry-after` (seconds; "Not every 429 carries it; the spend-cap 429 never does"), `anthropic-ratelimit-{requests,tokens,input-tokens,output-tokens}-{limit,remaining,reset}` (reset in RFC 3339). Cache-read input tokens do not count toward ITPM; `max_tokens` does not count toward OTPM. |
| Errors | https://platform.claude.com/docs/en/api/errors.md | 429 `rate_limit_error` (rate limit, monthly spend cap or Claude Code workspace spend limit); SDK retry rule: if `x-should-retry` (`true`/`false`) is present it is followed, otherwise connection errors, timeouts, 408, 409, 429 and >= 500 are retried; wait `retry-after` if present, otherwise exponential backoff 0.5-8 s. "Without the SDK, follow `x-should-retry` and `retry-after` in your own code and use backoff and a retry limit." |
| Pricing | https://platform.claude.com/docs/en/about-claude/pricing.md (S074, reviewed for MG-172/MG-176) | Prices are quoted per million tokens (MTok), separately for base input, cache writes, cache hits and output, per model; they change over time. No figure is copied into MidiGenesis. |

## R1 Where prices come from

- Decision: user-entered `ModelPrice` per exact model id (input, output, cache write, cache read per
  MTok; currency label). No built-in prices or model ids. Missing price -> `CostEstimate{known=false,
  reason="no price configured for model <id>"}` rendered "unknown (...)".
- Rationale: hard rule "no price data you cannot source" and prices differ by account/time (S074).
- Alternatives: ship a price table (rejected: stale/unsourced), fetch prices (rejected: automatic
  download, network).

## R2 Worst-case preflight

- Decision: before each attempt compute worst case = input upper estimate (ceil(chars/2) + 16 per
  turn, system prompt and serialized tools/schema included) + `maxTokens` output; check requests,
  input, output, total, cost, elapsed duration. Approval per crossed dimension, fail closed.
- Rationale: budgets must be enforced before sending (constitution III); output can never exceed
  `max_tokens`, so the output bound is exact; input bound is pessimistic and labeled.
- Alternatives: token counting endpoint (rejected: extra network call, its own consent); post-hoc
  enforcement (rejected: too late).

## R3 Rate-limit retries

- Decision: retry only `rate_limited` + `retryable` (MG-168 already maps `x-should-retry: false` to
  `retryable=false` and spend limits to `spend_limit`, non-retryable); bound default 2, max 5; wait
  `retry-after` (ms) if present else 1000 ms; refuse to retry when `retry-after` > `maxRetryWaitMs`
  (default 60 000); every retry is a new preflighted, recorded attempt.
- Rationale: errors page instructs "follow x-should-retry and retry-after ... use backoff and a retry
  limit"; spend cap never recovers by retrying (rate-limits page).
- Alternatives: transport-level silent retry (rejected: hidden billable retry); unbounded retry.

## R4 Billing of failed attempts

- Decision: attempts refused before sending cost nothing; attempts answered with an HTTP error
  status are counted as requests and charged 0 tokens with the label "error response, no usage
  reported"; attempts that may have reached the model without a response (timeout, network drop,
  cancellation in flight) are charged at worst case, labeled "usage not reported".
- Rationale: conservative where processing may have happened, without inflating the ledger for
  rejected requests. This is a local estimate, not an accounting claim; the provider's console is
  authoritative (documented in the guide).

## R5 Clock and cancellation

- Decision: `BudgetClock` interface (`nowMs`, `sleepMs(ms, cancelFlag)` returning false when
  cancelled); production uses `std::chrono::steady_clock` and 10 ms sleep slices.
- Rationale: deterministic tests (fake clock) and < 100 ms cancellation (SC-006).
