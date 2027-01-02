# Contract: check of a song

| Case | Answer | Exit code | Song folder |
|---|---|---|---|
| damage stops a check, `health` | the findings; `--json`: `integrity` is `problems` | 5 | unchanged |
| damage stops a check, `validate` | the findings | 5 | unchanged |
| the same, `backup` | refused | not 0 | no copy left |
| the same, before a write | `ws.health.integrity_unknown` | as the command has it | unchanged |
| stopped change, `health`, `validate`, `info`, `history`, `export` | `ws.open.stopped_change` and the advice | 7 | unchanged |
| stopped change, a writing command | does its work | 0 | the stopped change is taken back |

Findings for a check that stopped: `integrity_check: could not be finished (CODE)`, `foreign_key_check: could not be finished (CODE)`,
`record_check: could not read TABLE.COLUMN (CODE)`, `the stored objects could not be read (ws.store.corrupt)`.
