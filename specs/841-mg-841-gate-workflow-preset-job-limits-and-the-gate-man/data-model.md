# Data model: MG-841

## Gate run
| Field | Type | Rule |
|---|---|---|
| feature | string | `^MG-[0-9]{3,}$`, required |
| run_id | string | UTC `yyyyMMddTHHmmssZ`; reused on resume |
| source_revision | string | `git rev-parse HEAD` of the tree the steps run in (gate worktree when pinned) |
| worktree_dirty | bool | tracked changes at prepare time |
| kind | string | always `native-windows` (ledger rule for native evidence) |
| environment | object | os, machine, cmake, git, powershell [, cxx_compiler, qt6_dir] |
| requested_steps | string[] | the run's step list; resume reuses it |
| steps | Step[] | one per executed step, in execution order |
| gate_worktree | string | only in worktree mode; repo-relative when inside the checkout, else absolute (forward slashes) |

## Step
| Field | Type | Rule |
|---|---|---|
| name | string | a known step |
| command | string | the command as recorded by run-gates.ps1 for the same step |
| exit_code | int | process exit code |
| log | string | `.autonomy/evidence/<feature>/<run>/<step>.log` (forward slashes) |
| log_sha256 | string | lowercase SHA-256 of the log bytes |
| duration_s | number | seconds, 2 decimals |
| finished_utc | string | ISO 8601 UTC |

## State transitions
pending -> passed (exit 0, log hashed) | failed (exit != 0). Resume: passed with log present -> skipped; failed or
missing -> run again (the old entry is replaced and the new one appended at the end, as run-gates.ps1 does).
