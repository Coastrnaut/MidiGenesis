# Research: MG-2648

## R1 - Keeping the MG-678 precheck result identical

- **Decision**: a new overload with `PlanBounds`; the six-argument MG-678 function forwards empty bounds; step and wait
  lines are `std::optional` and are written to JSON only when present.
- **Rationale**: `core.r6_plan_budget_precheck` prints `toJson()` and checks `admitted()`/messages; nothing changes
  for it.
- **Alternatives**: default arguments on the existing function (same effect, but a changed signature for every
  caller's ABI in the runners; the overload is clearer).

## R2 - Which wait is "unavoidable"

- **Decision**: the local pace wait only: (calls - 1) x ceil(60000 / requestsPerMinute) ms, the same interval the
  pace logic (`BudgetedProvider::pace`, budget.cpp ~:465) enforces. Retry waits (up to `maxRateLimitRetries` x
  `maxRetryWaitMs` per call) are a worst case shown as information with `may_exceed`.
- **Rationale**: refusing on a worst case that rarely happens would block ordinary plans; the pace wait is certain.

## R3 - Late cancellation

- **Decision**: `lateCancel = sent && !ok && failure.kind == Cancelled`. `failedBeforeSending` (budget.cpp:357)
  already classes "cancelled before request" and `budget.cancelled` as unsent; every other cancel is sent and charged at
  worst case when no usage is reported (recordResult :496-503).
- **Rationale**: no charge rule changes; only the mark and the count are new.

## R4 - Section order source

- **Decision**: read `sections.detail[i].label_match` from `scoreVsTargets` (already computed by `sectionDetail` with
  `foldLabel`, adherence_instrument.cpp:117-127) for positions present on both sides; brief labels all empty ->
  `not_stated`.
- **Rationale**: one folding rule with the MG-668 instrument; no second comparison.
- **Alternatives**: comparing labels in `checkRequestedForm` itself (duplicate rule).

## R5 - Where the scope statement lives

- **Decision**: fixed arrays in `RequestedForm::toJson()` (`scope.checks`, `scope.not_established`) and in the new
  `BudgetLedger::countersJson()`; `capHitsJson()` keeps its exact MG-678 output (`core.r6_cap_hits` compares `"{}"`).

## R6 - Truncation source

- **Decision**: `StructuredResponse::stopReason` (provider.h:161): `MaxTokens` -> truncation; `None` -> stop_unknown;
  every other value counts as sent only. Counted for sent attempts only, in `recordResult`.
