# Data model: MG-1128

## PlanProvenance (extended)
- continuationTurns: 0 or 1; repairTurns unchanged; attempts counts all sends.

## Plan request chain
- first -> [continuation if stop=max_tokens with text] -> check -> [repair if check fails, turn <= 1].
- A repair request never gets a continuation; a continuation never repeats.

## Stop code (plan calls)
| stop | code |
|---|---|
| max_tokens (text or empty) | provider.max_tokens |
| refusal | provider.refusal |
| pause_turn | provider.pause_turn |
| context window | provider.context_window_exceeded |
| reserve shortfall | budget.tokens |
| sent, no answer | uncertain (status), no code duplicated |

## aisong result.json additions (`schema: mg.real.aisong/1`)
- plan_max_tokens (int), plan_continuations (0|1), budget_tokens_refusals (int)
- role_loops[]: {role, turns, outcome (success|<code>)}
- wire.results[].role (plan | role name), wire.results[].max_tokens (granted)
