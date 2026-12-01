# Data model: MG-463 Cost and token view

Derived only (read model over MG-485 rows).

## CostAttemptRow

| Field | Meaning |
|---|---|
| record | the stored `ProviderAttemptRecord` (ids, role, profile, model, state, reservations, usage, cost, overrun, failure code) |
| state | ledger state name (reserved, dispatched, completed, failed_unsent, failed_sent, uncertain, cancelled) |
| charge | `attemptCharge(record)`: requests, input, output, cost (optional) |
| open | state reserved or dispatched |
| tokenSource | `reported` (usage known), `reserved_estimate` (charged at reservation), `none` (counts nothing) |
| costSource | `estimate` (cost present), `unknown` (counted but no cost), `none` (counts nothing) |

## CapRow

| Field | Meaning |
|---|---|
| scope | `session` or the role name |
| dimension | requests, input_tokens, output_tokens, cost |
| limited, limit | limit > 0; 0 means no limit |
| settled, held | charges of settled attempts / of open attempts |
| remaining | max(0, limit - settled - held) when limited, else absent |
| upperBound | cost dimension with any counted unknown cost |

## ProviderShare

providerProfile, attempts, requests, input, output, known cost, unknown-cost count (within the period).

## CostTokenView

label, budgetExists, currency, limits, attempts (creation order), totals (`BudgetUsage`), caps (session first, then role
budgets in creation order), shares (sorted by profile id).

## BudgetPeriod

label, exists (a session budget with this label is stored), source (`audit`, `renewal`, `configured`).
