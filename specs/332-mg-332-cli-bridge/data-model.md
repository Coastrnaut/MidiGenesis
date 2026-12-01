# Data model: MG-332 CLI bridge

No new persistent data. The program reads and writes only existing workspace records through the service.

| Entity | Source | Notes |
|---|---|---|
| WorkspaceRecord | `WorkspaceService::info()` | id, title, schema version, app version, created |
| BranchRecord | `branches()` | name, kind, head, archived |
| RevisionRecord + token | `history()`, `snapshot()` | sequence, author, reason, score hash |
| LockDiagnosis | `ProjectLock::tryAcquire` (write paths) / non-blocking probe (read paths) | holder app, version, start time; no host/user/path |
| Export target | user path | derivative; refused inside the workspace directory or when existing without `--overwrite` |
| Command request | file or stdin | `mg.workspace.command/1`, <= 1 MiB |

Validation rules: history limit 1..1000; `--revision` must be a revision id the service knows; `--branch` a branch
name or id; `create` directory missing or empty.
