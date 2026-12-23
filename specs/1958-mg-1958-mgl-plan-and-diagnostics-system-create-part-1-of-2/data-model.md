# Data Model: MG-1958

## LoopCounts (one per run; JSON `counts` in the run JSON and the `auto run` result)
| Field | JSON | Type | Rule |
|---|---|---|---|
| briefId | brief | string | the caller's label, "" when none |
| refused | refused | int >= 0 | iterations with a repair or re-check refusal code |
| limitStop | limit_stop | int 0/1 | outcome is max_iterations or budget_* |
| repeatFailStop | repeat_fail_stop | int 0/1 | outcome is repeat_fail |
| repeatFail | repeat_fail | int or null | the option, null when off |

## BriefLoopCounts (sum per brief id, sorted by brief id)
| Field | Type |
|---|---|
| briefId | string |
| runs, refused, limitStops, repeatFailStops | int >= 0 |

## StopRules.repeatFail
Optional int, 2..64 when set (else orch.auto.loop.options "repeat_fail must be 2..64"). Off when unset.

## LoopProgress.repeatFailures
Int >= 0: consecutive most recent iterations that located the same fault and kept no candidate.
