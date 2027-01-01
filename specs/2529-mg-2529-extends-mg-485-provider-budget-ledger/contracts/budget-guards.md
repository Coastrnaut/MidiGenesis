# Contract: budget guards (MG-2529)

## Ledger (mg_core, include/midigenesis/workspace/provider_budget.h)
- `reserve(request)`: new refusals `ws.budget.cost_policy` (worst-case cost above the session's per-call ceiling, or
  unknown cost under a ceiling → `ws.budget.cost_unknown`) and `ws.budget.breaker_open`; input-token checks use
  `inputTokens + retainedContextTokens`. All in the one write transaction. `ws.store.busy` after the bounded wait.
- `setGuards(label, maxCallCostMicros, breakerThreshold, actor)`: person only (`ws.budget.not_permitted`), values
  checked (`ws.budget.limits`).
- `resetBreaker(label, actor)`: person only; writes `budget.breaker_reset`; never sends.
- `eligibility(request, calls)` → PlanEligibility; read-only (`ws.budget.plan` for calls outside 1..10000).
- `uncertaintyView(label)` → UncertaintyView; read-only.

## CLI (studio, read-only unless noted)
- `budget check` gains `"calls"` (integer 1..10000, default 1); result gains `eligibility`:
  `{"eligible", "calls", "calls_that_fit", "binding_limit"}`. Existing fields unchanged.
- `budget check` and `provider send` gain `"retained_tokens"` (integer 0..1000000000000, default 0): added to the input tokens of
  the reservation and stored with the attempt. Above 0 the answer has `retained_context_tokens` (in `reservation` / in the run
  answer and run file).
- `budget uncertainty` (new, read): `{"session"}` → `{"session", "groups": {"uncertain"|"retained"|
  "completed_no_result"|"failed"|"cancelled"|"open": {"count", "attempts": [...], "charge": {...}}}}`. Sends nothing.
- `budget set` (write, person) gains `"max_call_cost_micros"` and `"breaker_threshold"`; `budget breaker-reset` is a
  write row (person) under the same consent-free rule as `budget set`.

## Compatibility
- Workspaces before migration 0012: columns absent → old route, identical admissions (FR-009).
