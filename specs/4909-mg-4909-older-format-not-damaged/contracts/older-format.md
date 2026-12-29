# Contract: `health` and `validate` on a song of another format

| Song | `health` | `validate` | Exit |
|---|---|---|---|
| older format, nothing damaged | `integrity  ok`, `can save   yes`, line `ws.health.older_format: older format (N; this program uses M); ... No damage found. Not checked yet: ...` | the same text, then `nothing was changed` | 0 |
| older format, damaged | `problem:` lines, also for a check that damage stopped; `ws.health.corrupt`; only a restore is named | `problem:` lines, `the song file is damaged`, restore or import | 5 |
| cannot be opened for the check, or older and its check cannot be finished: busy, unreadable or protected | `integrity  unknown`, `ws.health.integrity_unknown` | `the song could not be checked: REASON` | 5 |
| the file is held by another program (when MG-4859 joins; until then as busy) | `error: ws.open.held` | `error: ws.open.held` | 7 |
| the file is only online (when MG-4859 joins) | `error: ws.open.online_only` | `error: ws.open.online_only` | 3 |
| newer format (`--json`: `{"ok": false, "error": {"code", "message"}}` in both) | `error: ws.schema.newer` | `error: ws.schema.newer` | 7 |
| this format | unchanged | unchanged | unchanged |

`health` still exits 7 for an older song when space, another session or a write-protected file stops saving.

`--json`, older format, nothing damaged: `ok` true, `problems` [], and
`"olderFormat": {"schema": N, "current": M, "message": "..."}`. `validate` reports `branches` 0 and `versionsChecked` 0, as the
history is not read before the upgrade, and `auditChain` is `{"status": "not_checked"}`; `message` says so. `health` has `lastCommit`
null and one entry in `issues` (`ws.health.older_format`), although nothing is wrong. A damaged older song has no `olderFormat`.
When the song could not be checked, `validate` has `couldNotCheck` true.

Neither command writes a file into the song's folder, except the two journal helper files that any reader may leave behind.
