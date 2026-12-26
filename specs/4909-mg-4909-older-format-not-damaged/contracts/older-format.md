# Contract: `health` and `validate` on a song of another format

| Song | `health` | `validate` | Exit |
|---|---|---|---|
| older format, nothing damaged | `integrity  ok`, `can save   yes`, line `ws.health.older_format: older format (N; this program uses M), not damaged; ...` | the same text, then what was checked, then `nothing was changed` | 0 |
| older format, damaged | `problem:` lines, `ws.health.corrupt` | `problem:` lines and the ways out | 5 |
| newer format | `error: ws.schema.newer` | `error: ws.schema.newer` | 7 |
| this format | unchanged | unchanged | unchanged |

`health` still exits 7 for an older song when space, another session or a write-protected file stops saving.

`--json`, older format, nothing damaged: `ok` true, `problems` [], and
`"olderFormat": {"schema": N, "current": M, "message": "..."}`. `validate` reports `branches` 0 and `versionsChecked` 0, as the
history is not read before the upgrade; `message` says so.

Neither command writes a file into the song's folder.
