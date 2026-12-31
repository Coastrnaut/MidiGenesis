# Research: MG-2354

## R1 Where the tally lives
- Decision: a Qt-free `mg::ai` module beside resilience (src/ai/provider/outcome_tally.cpp).
- Rationale: it needs only `StructuredResponse`/`ProviderFailure` and `failedBeforeSending` (budget.h:293); the batch
  sender (also mg::ai) can use it; mg_core stays the home of rules.
- Alternatives: put it in mg::ws next to MG-341 outcomes (the ai layer must not depend on workspace; rejected).

## R2 Group rules (classifyUnitOutcome)
- Decision, in order: mock flag recorded separately; `r.ok && musicStored` → music kept; `r.ok` → answered without
  music; `!sent && kind == Cancelled` → cancelled; `!sent` or `failedBeforeSending(f)` → refused before sending;
  `sent && possiblyProcessed(f)` → uncertain (held); any other sent failure → answered without music. A unit with no
  outcome → not attempted.
- Since 2026-12-31, before the `!sent` rules: `uncertain` → uncertain (held), whatever `sent` and the kind say; `batch.canceled` →
  cancelled; `batch.expired` → refused before sending. The last two are group names only: the attempt was sent, `notProcessed` lists
  it, and its worst case stays booked (FR-008).
- `possiblyProcessed(f)`: kinds ServerError, Overloaded, Timeout, Network, `Cancelled` after sending, and the
  stream-cut codes (`provider.stream_idle`, `stream.*`) whatever the kind; uncertain delivery arrives as kind Network
  (the fault injection uses code `mock.uncertain_delivery`, fault_injection_provider.cpp:264); never RateLimited
  or SpendLimit (refused before processing), never a refusal before sending, never `batch.canceled` or `batch.expired`.
- Rationale: mirrors `mg::ws::classifyFailure` rules 4-5 (retry_policy.cpp) plus 529, giving the containment of
  Clarification 3.

## R3 The held mark in the in-memory pipeline
- Decision: `ProviderFailure.held` (default false). In `BudgetedProvider::send` at the `!decision.retry` return
  (budget.cpp:550-552): if `ledger_.attempts().back().sent && possiblyProcessed(r.failure)` set `held = true` and
  append " (held for you: it may have been processed and charged; it is sent again only if you choose to retry)".
- Rationale: the budget loop is the one retry owner of the in-memory pipeline (MG-494); it knows whether the attempt
  was sent.
- Alternatives: a new FailureKind (breaks every switch and MG-177 tables; rejected).

## R4 Pinning the resend rule
- Decision: a table over every `FailureKind` × {`resilientRetryPolicy()`, `rateLimitOnlyPolicy(2, 60000)`, a hand-built
  policy listing the kind}: `validateRetryPolicy` refuses every hand-built non-rate-limit policy; `decideRetry` never
  returns retry for a non-rate-limit kind; through `BudgetedProvider` over a `FaultInjectionProvider` scheduling
  ServerError, Timeout and UncertainDelivery then success, the inner provider counts exactly 1 call; a rate limit then
  success counts 2.
- Rationale: code already enforces the rule; the test prevents regression and is the evidence for FR-005.

## R5 Batch wiring (taken out on 2026-12-31: the one-request batch gets no tally, spec.md, session 2026-12-31)
- Decision: `OutcomeTally tallyBatch(const BatchCollected&, const std::vector<std::string>& planned,
  const std::function<bool(const BatchItemOutcome&)>& musicStored)`; `missing` items are sent with no result →
  uncertain (held) when the batch was submitted (`ok`), and the whole tally is refused when `pending`.
- Rationale: the batch is the existing caller that plans many musical units at once.

## R6 Planted revert
- Decision: the test builds the MG-177-era summary (count only successful answers, no held mark) and asserts that the
  AC checks would fail on it (denominator 8 instead of 12; no held units).
