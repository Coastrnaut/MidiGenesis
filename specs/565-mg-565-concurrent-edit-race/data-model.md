# Data model: MG-565

No stored data changes.

| Entity (test) | Fields | Rules |
|---|---|---|
| Song fixture | Lead and Bass, 8 bars, one note per bar | stable note ids |
| Run state | observed snapshot, stored candidate, task id, counters (commits, stale refusals, rebases, conflicts, approvals) | touched only inside writer jobs |
| Schedule | list of (actor, step) | deterministic order or seeded delays |
| History check | per version: operation, parent, changed notes | FR-001..FR-006 |
