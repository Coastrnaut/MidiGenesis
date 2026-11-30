# Provider operations: budgets, resilience, local servers, privacy and audit

MidiGenesis works fully offline. This guide covers what happens once a user explicitly enables a model
provider (Claude over the official API, a local OpenAI-compatible server such as LM Studio, or an
approved compatible HTTPS host). Every provider request goes through the same guarded transport
(networking policy, consent, TLS, no redirects). Mock providers only exercise protocols; they are never
reported as real model results. Real-model validation is owner-run (MG-181).

## Cost and rate budget (MG-176)

A session's provider use can be limited by a `BudgetedProvider` (core, `midigenesis/ai/budget.h`)
wrapped around any provider:

| Limit | Meaning (0 = unlimited) |
|---|---|
| requests | requests handed to the provider (every retry counts) |
| input tokens | input + cache-creation + cache-read tokens |
| output tokens | output tokens; a request's `max_tokens` is its worst case |
| total tokens | input side + output |
| cost | estimated from **your** prices; requires known prices |
| duration | wall-clock time since the session started |
| requests per minute | local pace; waits (cancellable) instead of refusing |

- **Checked before sending.** Each attempt is compared with its worst case (one more request, a
  pessimistic input estimate of about one token per two characters, the full `max_tokens` output and
  the cost of both). If any limit could be crossed, the attempt is **not sent** unless an approver
  explicitly allows that one attempt; without an approver it is refused with `limit_exceeded`
  (`budget.requests`, `budget.cost`, ...).
- **Prices are yours.** MidiGenesis ships no prices and no model ids. Enter the per-million-token
  prices from your provider's pricing page (for Claude: the official pricing page) for the exact
  model id you use. Without a price the cost reads `unknown (no price configured for model ...)`,
  never zero; with a cost limit set, an unknown price needs approval ("cost unknown").
- **The ledger** lists every attempt: sent or not, retry index, reported tokens (or the worst case,
  labeled "usage not reported", when the provider reports none), and the estimated or unknown cost.
  Error responses with no usage are counted as requests and assumed not billed. The ledger holds
  counts and codes only, never prompt text or keys. It is a local estimate: your provider's console
  is the authoritative bill.
- **Rate limits (HTTP 429).** A retryable rate limit is retried at most `maxRateLimitRetries` times
  (default 2, maximum 5), after the provider's `retry-after` (or 1 s when none is given), only if that
  wait is at most `maxRetryWaitMs` (default 60 s). Every retry is a full, budget-checked and recorded
  attempt: no retry is hidden. A spend-limit 429 (`enforced_spend_limit_reached`, no `retry-after`)
  and responses carrying `x-should-retry: false` are never retried. Cancelling during a wait returns
  within about 10 ms.

Provider facts used here were verified on the official Claude documentation on 2026-11-30 (rate
limits, errors, pricing pages); see `specs/176-mg-176-cost-and-rate-budget/research.md`.
