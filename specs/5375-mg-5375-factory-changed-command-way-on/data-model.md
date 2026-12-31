# Data model: MG-5375

Nothing new is stored.

| Group | Rule |
|---|---|
| unsent | no recorded start and no attempt folder; or every attempt was surely refused before its start |
| sent | an attempt has an answer or a cost |
| uncertain | a recorded start without an end; a missing or unreadable record; an attempt that is running |

Each song of the plan is in exactly one group. When in doubt, it is uncertain.

The record of an attempt that was surely refused before its start gets `cost_usd_eq` 0 and `budget.settled` true. These fields exist.
