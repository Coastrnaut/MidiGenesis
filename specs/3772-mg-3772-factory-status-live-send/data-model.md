# Data Model: cell states seen by a person (MG-3772)

| Latest attempt | Run lock | state | class | next action |
|----------------|----------|-------|-------|-------------|
| sending, no recovery.json | live runner | sending | live | the live runner is sending this cell; wait for its outcome (do not rerun) |
| sending, no recovery.json | none or not live | uncertain | uncertain | the send has no outcome (interrupted); check the account, then factory rerun --cell N (unchanged) |
| sending, recovery.json | any | from recovery.json (unchanged) | | |
| any other | any | unchanged | | |

`factory status --json` adds `runner_live` (bool).
