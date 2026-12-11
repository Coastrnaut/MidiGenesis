# Data model: RP-217

| Entity | Fields | Rules |
|---|---|---|
| Protocol section | N1/N3/N5, source lines, inputs, unit, denominators, outcomes, rule, strata, exclusions, log path | fixed at the protocol commit |
| Unit row | unit id, stratum, denominator row, outcome | after each run |

State: protocol `draft` -> `fixed` (research lead commit sha) -> `run` (after T6, log path) -> `reported`.
