# Data Model: MG-1369

## RateLimitReading (new, mg_core)
| Field | Type | Rule |
|---|---|---|
| family | enum {Claude, Compatible} | which header set was read |
| requestsRemaining | optional int64 | >= 0 |
| requestsResetInMs | optional int64 | >= 0; a past time reads as 0 |
| tokensRemaining | optional int64 | >= 0 |
| tokensResetInMs | optional int64 | >= 0 |
| unreadable | vector<string> | header names whose value could not be read (logged, ignored) |

Absent on a response with none of the headers. Never serialised to a provider, hashed or shown as model text.

## BudgetLimits (changed)
- `bool paceFromHeaders = false`. `stricterLimits`: true if either is true. A stored limit set without it reads false.

## AttemptRecord (changed)
- `std::string paceSource` ("", "requests", "tokens", "requests+tokens", "local"), set with `waitBeforeMs` when the
  wait came from pacing. Empty for a retry wait or no wait, so existing records are unchanged.

## Failure codes
- `budget.pace_header` (LimitExceeded): the needed wait exceeds `maxRetryWaitMs` or the remaining session time; nothing
  was sent.
