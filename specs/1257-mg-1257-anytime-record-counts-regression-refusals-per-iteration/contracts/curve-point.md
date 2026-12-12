# Contract: curve point (MG-1257)

`studio auto curve --run N --json` -> `result.points[*]`: iteration, evaluations, provider_calls, cost_micros,
best_satisfied, hard_total, best_revision (MG-761/767) and **regressions_refused** (integer >= 0; refused candidates of
that iteration whose re-check found a previously satisfied constraint broken). Library: `LoopRun::anytime[*].toJson()`
carries the same key. Mock/offline only, 0 USD.
