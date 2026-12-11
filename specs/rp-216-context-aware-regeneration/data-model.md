# Data model: RP-216

| Entity | Fields | Rules |
|---|---|---|
| Case | fixture, track, start_bar, end_bar, seed, arm | 24 x 5 x 2 |
| Measure | id, formula, direction, primary/secondary, planted clean/broken case | fixed at the protocol commit |
| Paired row | case key, measure, A, B, B-A, status | after T6 and MG-1061/1062 |

State: protocol `draft` -> `fixed` (research lead commit sha) -> `run` (after T6, log path) -> `reported`.
