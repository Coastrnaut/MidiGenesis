# Data model: MG-758 autonomous production loop

| Entity | Fields | Rules |
|---|---|---|
| LoopOptions | plan text or mock provider, brief targets, located constraints, seed, arm, maxIterations (1..64, default 8), recurrence ceiling (0..1), excluded tracks, locator/selector/stop (null = defaults), candidate hook (tests) | exactly one plan source; provider must be a mock |
| LoopCheck | id (`brief.<field>`, `chord_fit.<track>`, `located.<nn>`), family, satisfied, distance (>= 0), repairable, track, bars, detail | hard checks only; sorted by id |
| LoopEvaluation | revision (`r1-` sha256 of plan + score), checks, satisfiedHard, hardTotal, failedDistance, recurrence (known, value), guardFlagged, seams | deterministic for a song |
| LocatedFault | checkId, track, fromBar..toBar, target `engine` | only repairable checks |
| LoopCandidate | project (plan + score), evaluation, source (`offline`, `mock`), seed | |
| LoopStep | index (0..), iteration, kind, revisionIn, revisionOut, evaluation, fault, action, seed, reason, code | no timestamps or ids |
| LoopRun | outcome, iterations, evaluations, providerRequests, steps, staged revisions, finalRevision, mainBefore, mainAfter, providerLabel, final evaluation | mainBefore == mainAfter always |
| MockScript | id, description, responses, providerRepairs, plan text, brief, located, limits, seed, maxIterations, ceiling, expected outcome and steps | schema `mg.auto.mock_script/1` |

State: iteration 0 (plan, realise, check, stage) -> iterations 1..N (locate, repair, check, recheck, select, stage?) ->
stop (one outcome). The draft head after the run is the last staged revision.
