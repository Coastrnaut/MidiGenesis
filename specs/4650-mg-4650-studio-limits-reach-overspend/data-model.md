# Data Model: MG-4650

No stored schema change.

## SongSpan (new, part of a reservation request; not stored)
| Field | Meaning | Rule |
|---|---|---|
| labelPrefix | which session budgets count | "studio "; 1..16 printable bytes |
| way | the provider kind name that counts | "claude" or "local_compatible"; rows match by equal text or "<way>:" prefix |
| maxRequests, maxTotalTokens, maxCostMicros | the person's limits | 0 = no limit; same ranges as BudgetLimitValues |
| currency | label for the sentence | 1..8 bytes |
| requestsPlace, tokensPlace, costPlace | where each limit is set | plain words, at most 96 bytes each |

Absent span: the reservation is admitted as today.

## Song total since renewal (derived in the transaction)
requests, input + output tokens, known cost, count of unknown-cost rows; from attemptCharge of the counted rows (research R2).

## Attempt / audit profile text
"<kind>" or "<kind>:<pp_ + 16 hex>" (research R3), at most 64 bytes (existing rule).
