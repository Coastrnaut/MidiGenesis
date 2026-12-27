# Research: MG-2529

## R1 Where the new checks run
- Decision: inside `admit()` / `reserve()` in src/workspace/provider_budget.cpp, in the existing single write transaction.
- Rationale: MG-485's concurrency proof (`core.provider_budget_concurrency`) rests on that transaction; any check outside
  it can be raced (AC-1).
- Alternatives: a separate pre-check in the provider decorator (raceable, rejected); a mutex in the ledger (does not
  cover separate store handles, rejected).

## R2 Retained context
- Decision: `ReservationRequest.retainedContextTokens` (default 0) is added to the worst-case input tokens and stored on
  the attempt as `retained_context_tokens` (nullable; NULL reads as 0).
- Rationale: callers already know the context they resend; storing it lets the view and audits explain charges.
- Alternatives: fold it into inputTokens silently (loses the explanation, rejected).

## R3 Cost policy and breaker storage
- Decision: nullable columns on `provider_budgets` (session rows only): `max_call_cost_micros`, `breaker_threshold`.
  NULL or 0 = off (old route). Set via `setGuards()` (person only) and `budget set --max-call-cost --breaker`.
- Rationale: they belong to the session budget the person opened; role rows ignore them.
- Alternatives: a new table (more joins, no benefit).

## R4 Breaker count
- Decision: derived from stored attempts each admission: walk the session's settled sent attempts (completed,
  failed_sent, uncertain) newest first, stopping at the newest `budget.breaker_reset` event time; open when the newest K
  are all failed_sent or uncertain. No stored counter (nothing to drift).
- Alternatives: a stored counter column (can disagree with rows after a crash, rejected).

## R5 Eligibility
- Decision: `ProviderBudgetLedger::eligibility(request, calls)` runs the same rule on a read transaction, N times
  cumulatively, and returns {eligible, bindingLimit, callsThatFit}. The CLI's private `admission()` duplicate
  (studio_provider.cpp:218) is replaced by a call to it with calls = 1, so the CLI and the ledger cannot drift.
- Rationale: AC-2 distinct from single-call reservation; reserving nothing.

## R6 Liveness
- Decision: rely on the store's bounded write wait (MemoryWorkspaceStore 5000 ms default, SQLite busy timeout set at
  open) and assert in the test that 64 racers all return within 5 s; `ws.store.busy` is a refusal, never retried.

## R7 Retained musical result
- Decision: an attempt counts as "retained" when a request-journal entry links it (`request_journal.provider_attempt_id`,
  migration 0006) and that entry's outcome is committed (a candidate stored). Completed attempts with no link or no
  candidate are "completed, no retained result".
- Alternatives: treat every completed attempt as retained (the very mix AC-3 forbids).

## R8 Mock labelling
- Decision: the view marks an attempt mock when its provider profile is a mock/replay profile (`mock:`/`replay:`
  profile ids used by the studio CLI); mock attempts never count toward a real model's results.
