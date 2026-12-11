# Data model: RP-213

| Entity | Fields | Rules |
|---|---|---|
| Relation | id R01..R12 / NC1, transform, component rule, expectation (invariant / equivariant map / not applicable), planted input, planted control, E41 difference | fixed at the list commit |
| Component | name, class, source (catalog at RC sha) | enumerated at run time, before any case |
| Case result | relation, component, input id, seed, outcome, counterexample | after T6 only |

State: protocol `draft` -> `fixed` (research lead commit sha) -> `run` (after T6, log path) -> `reported`.
