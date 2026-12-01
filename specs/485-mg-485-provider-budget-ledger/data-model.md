# Data model: MG-485 Provider budget ledger

Migration `0002_provider_budget.sql` (user_version 2). STRICT tables, RESTRICT foreign keys, every FK column indexed.

## provider_budgets

| Column | Type / bound | Notes |
|---|---|---|
| id | TEXT 40, prefix `bdg_` | MG-318 typed id |
| kind | `session` \| `role` | |
| parent_id | TEXT -> provider_budgets.id | NULL iff kind = session |
| session_label | TEXT 1..64 bytes | opaque label chosen by the host |
| role | TEXT 1..32 | NULL iff kind = session |
| max_requests, max_input_tokens, max_output_tokens, max_cost_micros | INTEGER >= 0 | 0 = unlimited |
| currency | TEXT 1..8 | label only |
| created_at | UTC text 24 | |

Unique: session_label among session rows (partial index); (parent_id, role).

## provider_attempts

| Column | Type / bound | Notes |
|---|---|---|
| id | TEXT 40, prefix `pat_` | |
| session_budget_id | -> provider_budgets.id, NOT NULL | |
| role_budget_id | -> provider_budgets.id, NULL | when the role has a budget |
| role | TEXT 1..32 | |
| provider_profile | TEXT 1..64 | opaque MG-483 profile id (never credentials) |
| model | TEXT <= 128 bytes | label |
| state | reserved, dispatched, completed, failed_unsent, failed_sent, uncertain, cancelled | |
| dispatched | 0/1 | set once handed to the provider |
| reserved_input_tokens, reserved_output_tokens | INTEGER >= 0 | |
| reserved_cost_micros | INTEGER >= 0 or NULL (unknown) | |
| usage_known | 0/1 | input_tokens/output_tokens NULL unless 1 |
| input_tokens, output_tokens | INTEGER >= 0 | reported (input includes cache creation/read) |
| cost_micros | INTEGER >= 0 or NULL (unknown) | reported-usage cost estimate |
| overrun | 0/1 | reported usage exceeded the reservation |
| failure_code | TEXT <= 64 | empty on success |
| created_at, updated_at | UTC text 24 | |

## State transitions

```
reserved --markDispatched--> dispatched
reserved --settle(failed_unsent | cancelled)--> failed_unsent | cancelled   (released)
reserved | dispatched --settle(completed | failed_sent)--> completed | failed_sent
dispatched --settle(cancelled)--> cancelled (charged: it was dispatched)
reserved | dispatched --recover--> uncertain
terminal states: no further transition
```

## Charge of one attempt

| State | requests | tokens | cost |
|---|---|---|---|
| reserved, dispatched, uncertain | 1 | reserved | reserved (unknown if NULL) |
| completed, failed_sent | 1 | reported if usage_known else reserved | reported cost if known, else reserved, else unknown |
| cancelled | dispatched ? 1 : 0 | dispatched ? reserved : 0 | dispatched ? reserved : 0 |
| failed_unsent | 0 | 0 | 0 |

Totals of a budget = sum over its attempts (session: session_budget_id; role: role_budget_id). Unknown costs are
counted (`unknownCostAttempts`), so a known-cost total is a lower bound when that count is non-zero.
