# Data model: RP-031

| Entity | Fields | Rules |
|---|---|---|
| Slot | id (table.row.column), §5 step, source type, status | status empty → filled / unknown (reason) / n/a (reason); "empty" counts 0 at acceptance |
| Trace row | slot id, value, file (repo-relative; out-repo commit), sha256, step | only files released at or after T6 |
| Method-8 pin | item, reference (3190b5597 or manifest cddd8b152), sha256 | recomputes equal at fill time |
| Review sheet | reviewer id, time EST, items re-traced, verdict, findings | reviewer wrote no part of the fill |

State: record `prepared` (now) → `filling` (after T6) → `filled` (0 empty) → `reviewed` (non-writer PASS).
