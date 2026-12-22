# Data model: MG-2648 (in memory, no storage)

## PlanBounds (input)

| Field | Rule |
|---|---|
| `stepAllowance` | optional int; absent or 0 = no step check; < 0 -> `budget.plan_invalid` |
| `maxWaitMs` | optional int64; absent or 0 = no wait check; outside 1..86,400,000 -> `budget.plan_invalid` |

## PlanPrecheck additions

| Field | Meaning |
|---|---|
| `steps` (optional PlanStepLine) | `allowance`, `calls`, `withRetries` = calls x (1 + maxRateLimitRetries), `over` = calls > allowance |
| `wait` (optional PlanWaitLine) | `boundMs`, `paceWaitMs` = (calls - 1) x ceil(60000 / rpm) (0 when pace off or calls <= 1), `retryWaitWorstMs` = calls x maxRateLimitRetries x maxRetryWaitMs, `over` = paceWaitMs > boundMs, `mayExceed` = paceWaitMs + retryWaitWorstMs > boundMs |
| `lateCancelled` | `BudgetTotals::lateCancelledAttempts` of the used totals |

`admitted()` = no share line over and no `steps.over` and no `wait.over`. Gate code: first failing in order share
(`budget.plan_over_share`), steps (`budget.plan_over_steps`), wait (`budget.plan_wait_over_bound`); the message names
every failing check; `failedChecks()` lists all codes.

## Ledger additions

- `AttemptRecord::lateCancel` (bool), `BudgetTotals::lateCancelledAttempts` (int).
- `StopCount { int sent = 0, maxTokens = 0, stopUnknown = 0; }`, `stopCounts()`: class -> StopCount.
- `countersJson()`: `{"cap_hits": <capHitsJson>, "scope": {"counts": "events", "not_established": ["musical quality"]}, "stops": {"<class>": {"max_tokens", "sent", "stop_unknown"}}}`, sorted keys.

## RequestedForm additions

- `sectionOrder` (FormField): field `section_order`, status `delivered` | `missing` | `not_stated`, requested and
  delivered = comma-joined labels; `firstDifference` (1-based position, 0 when none).
- `missing` makes `status` `incomplete`; not_checked results leave it `not_stated`.
- `toJson()` adds `section_order` and `scope`: `{"checks": ["sections", "section_order", "length", "tempo"],
  "not_established": ["human_referenced_soft_bands", "genre_soft_ranges", "musical_quality"]}`.
