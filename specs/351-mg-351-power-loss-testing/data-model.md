# Data model: MG-351 Power-loss testing

No product data change.

| Entity | Fields |
|---|---|
| Kill point | save number (3), statement index (1..k), phase (before, after) |
| Acknowledgement | n, version id, envelope hash (helper output line `ACK`) |
| Outcome per kill point | acks read, versions after reopen, in-flight present (yes/no), integrity problems (0 expected), next commit ok |

Oracle per kill point: versions after reopen = initial + acks (+1 allowed only when the phase is `after` at the last
statement, i.e. COMMIT ran); every ACK'd id has the same envelope hash; an extra version decodes completely.
