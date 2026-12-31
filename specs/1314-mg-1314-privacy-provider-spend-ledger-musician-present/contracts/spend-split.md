# Contract: spend split in the musician's displays (MG-1314)

## Core (mg_core, Qt-free)
- `ChargeBasis chargeBasis(const ProviderAttemptRecord&)` and `SpendSplit spendSplit(const std::vector<ProviderAttemptRecord>&)`
  in include/midigenesis/workspace/provider_budget.h. Pure, read-only, never throw.
- `CostTokenView.split` (include/midigenesis/workspace/cost_token_view.h).

## Totals text (cost tab and AI activity line)
`totalsText(view)` for a session with a budget, in this order:
`<n> recorded attempts, <r> counted requests, <i> input and <o> output tokens counted; answered: about <B> by your prices
(<nb> requests)[ (a lower bound: <k> attempts have an unknown cost)]; set aside for requests without a known cost: up to
<W> (<nw> requests)[ (a lower bound: ...)][; <l> requests to a local or compatible model server with no price set]; together
<T> for this song since this window opened | in this budget period[...existing open/uncertain/overrun notes]. The
provider's bill is not known here.`
Amounts use `formatCostMicros` with the session currency. The sum never appears without B and W.

## `studio budget show --json` (row `budget show`, read-only, exit codes unchanged)
Each `sessions[].usage` keeps `requests`, `input_tokens`, `output_tokens`, `known_cost_usd`, `unknown_cost_attempts`
and adds:
```json
"billed": {"attempts": 2, "cost_usd": 0.5, "unknown_cost_attempts": 0},
"booked": {"attempts": 1, "worst_case_usd": 1.0, "unknown_cost_attempts": 0}
```
`billed.cost_usd + booked.worst_case_usd == known_cost_usd` (same micro-unit sums, converted once each).

## AI activity
`ActivityCost` carries the billed and booked counts and micro-units; `text()` uses the totals text above.

## Never
No reservation, send, retry, resend, provider or key switch on any read; no prompt, response, credential, e-mail or
path in any field.
