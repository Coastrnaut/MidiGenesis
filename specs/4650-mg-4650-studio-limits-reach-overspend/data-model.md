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

| countFrom | the kept first-check moment (FR-014 (c)) | read again before every reservation; an unreadable or unwritable one refuses (`countFromUnreadable`, `countFromUnwritable`) |

Absent span: the reservation is admitted as today.

## Start a new count (stored event, no schema change)
`budget.count_restarted` on the window's period, payload `{"actor", "attempts": [N per session budget, in sessionBudgets()
order], "renewals": R}` (ruling 484). A press stored without `attempts` counts by its time.

## Song total since the count started (derived in the transaction)
requests, input + output tokens, known cost, count of unknown-cost rows; from attemptCharge of the counted rows (research R2).

## Attempt / audit profile text
"<kind>" or "<kind>:<pp_ + 16 hex>" (research R3), at most 64 bytes (existing rule).
