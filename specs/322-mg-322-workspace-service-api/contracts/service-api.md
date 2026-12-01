# Contract: workspace service and shared command contract (MG-322)

Headers: `include/midigenesis/workspace/store.h`, `service.h`, `commands.h` (mg_core, Qt-free).

## Storage port

- `WorkspaceStore::read()` -> `StoreReader` (consistent snapshot); `write()` -> `StoreTransaction` (single writer;
  `ws.store.busy` after the busy timeout, `ws.store.read_only` on read-only storage); `readOnly()`.
- `StoreReader`: `workspace()`, `branches()`, `revision(id)`, `latestCheckpoint(branch)`, `maxSequence()`, `blobs()`.
- `StoreTransaction`: reader + `writeBlobs()`, `insertWorkspace`, `insertBranch`, `setBranchHead`, `insertRevision`,
  `insertCheckpoint`, `appendEvent`, `commit()`. Destruction without commit rolls back.

## Service (`WorkspaceService`)

`create(store, title)`, `open(store)`, `info()`, `readOnly()`, `snapshot(branch)`, `branches()`, `stage(req, actor)`,
`commit(req, actor)`, `restore(branch, baseToken, target, kind, reason, actor)`, `createBranch(name, kind, from,
actor)`, `history(branch, limit)`, `checkpoint(branch, reason, draft, actor)`, `latestCheckpoint(branch)`.
Branch arguments accept a branch name or a `brn_` id.

Error codes: `ws.service.no_workspace`, `ws.service.exists`, `ws.service.read_only`, `ws.service.branch`,
`ws.service.revision`, `ws.service.stale`, `ws.service.locked`, `ws.service.not_permitted`, `ws.service.noop`,
`ws.service.text`, `ws.service.limit`, `ws.service.merge`, `ws.service.name`, `ws.service.kind` (restore with a
non-restore kind, a second main branch), `ws.schema.newer`, plus propagated `ws.envelope.*`,
`ws.blob.*`, `ws.store.*`, `ws.id.*`.

## Command contract (`executeCommand(service, request, caller)`)

Request `{"schema":"mg.workspace.command/1","command":<name>,"params":{...}}`; response
`{"schema":"mg.workspace.command/1","ok":true,"result":{...}}` or `{"schema":...,"ok":false,"error":{"code","message"}}`.
The caller is supplied by the host (`hostActor(Host::Cli|Gui|Mcp)`); payload fields naming a caller are ignored.

| Command | Params | Result |
|---|---|---|
| `workspace.info` | - | id, title, createdAt, schemaVersion, readOnly |
| `branch.list` | - | branches[] |
| `branch.create` | name, kind (draft/alternative), from (rev id or branch) | branch |
| `snapshot.read` | branch | branch, revision, sequence, token, envelopeHash, planState, score, constraints, locks |
| `change.stage` | branch, base, kind, reason, scope?, score?, constraints?, mergeParents? | baseRevision, projectedHash, noop |
| `change.commit` | as change.stage | revision, sequence, token |
| `revision.restore` | branch, base, target, kind (restore/undo/redo), reason | revision, sequence, token |
| `history.list` | branch, limit (1..1000) | revisions[] newest first |
| `checkpoint.create` | branch, reason (timer/stage/close/manual), draft? | checkpoint |
| `checkpoint.latest` | branch | checkpoint or null, draft |

Command errors: `ws.command.schema`, `ws.command.unknown`, `ws.command.param`.

## Architecture rule

Only the storage adapter (MG-323, `src/workspace_qt/`) and the rebuildable library index (`src/qt/library.cpp`) may
contain database access. `scripts/workspace_access_check.py` scans GUI, CLI, MCP, visual host and core workspace
sources for `QSqlDatabase`, `QSqlQuery`, `QSQLITE`, `sqlite3_` and `workspace.sqlite` and fails on any hit.
