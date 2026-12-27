# Data Model: MG-2529

## ProviderBudgetRecord (extended, session rows)
| Field | Type | Rule |
|---|---|---|
| maxCallCostMicros | optional int64 | 0..kMaxCostMicros; nullopt/0 = no cost policy |
| breakerThreshold | optional int | 0..1000; nullopt/0 = no breaker; negative refused `ws.budget.limits` |

## ProviderAttemptRecord (extended)
| Field | Type | Rule |
|---|---|---|
| retainedContextTokens | int64 | 0..kMaxReservedTokens; NULL column reads 0 |

## ReservationRequest (extended)
- retainedContextTokens (int64, default 0): added to inputTokens for every input-token check.

## PlanEligibility (new, read-only result)
- eligible (bool), callsRequested (1..10000), callsThatFit (0..N), bindingLimit (`requests` | `input_tokens` |
  `output_tokens` | `cost` | `cost_policy` | `breaker` | empty), bindingBudget (`session` | `role`).

## UncertaintyView (new, read-only result)
- session label; groups: `uncertain`, `retained`, `completed_no_result`, `failed`, `cancelled`, `open`.
- per group: attempt ids, count, charge (AttemptCharge sum); per attempt: role, model label, mock flag.
- Every attempt of the session is in exactly one group.

## Events
- `budget.breaker_reset` (subject = session budget id, actor = user); the breaker count restarts after it.

## State rules
- Breaker open ⇔ breakerThreshold K > 0 and the newest K settled sent attempts after the last reset are all
  failed_sent or uncertain.
- Admission order (first failing check wins): breaker, cost policy, role limits, session limits (MG-485 order kept).
