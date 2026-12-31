# Data Model: MG-1369

## RateLimitReading (new, mg_core)
| Field | Type | Rule |
|---|---|---|
| requestsRemaining | optional int64 | >= 0 |
| requestsResetInMs | optional int64 | >= 0; a past time reads as 0 |
| tokensRemaining | optional int64 | >= 0 |
| tokensResetInMs | optional int64 | >= 0 |
| unreadable | vector<string> | header names whose value could not be read (logged, ignored) |
| place | string | one hash of address, key and model; empty: not known |

Absent on a response with none of the headers. Never serialised to a provider, hashed or shown as model text.

## RateLimitBook (new, mg_core)
- The last reading of each place with its time on the budget clock, or that answers came without such headers. In memory only, one
  book for the program (the provider factory), thread-safe. A budget layer without one keeps its own.

## BudgetLimits (changed)
- `bool paceFromHeaders = false`. `stricterLimits`: true if either is true. A stored limit set without it reads false.

## AttemptRecord (changed)
- `std::string paceSource` ("", "requests", "tokens", "requests+tokens", "local", "local+...", "none(...)") and `paceWaitMs`, the part
  of `waitBeforeMs` that was pacing. Empty for a retry wait or no wait, so existing records are unchanged.

## Failure codes
- `budget.pace_header` (LimitExceeded): the needed wait exceeds `maxRetryWaitMs` or the remaining session time; nothing
  was sent.
