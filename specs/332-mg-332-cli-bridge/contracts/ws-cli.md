# Contract: midigenesis_ws (MG-332)

```text
midigenesis_ws --version
midigenesis_ws create DIR --title TEXT [--json]
midigenesis_ws info DIR [--json]
midigenesis_ws history DIR [--branch NAME|ID] [--limit N] [--json]          (default main, 20; N in 1..1000)
midigenesis_ws validate DIR [--json]
midigenesis_ws export DIR --out FILE [--branch NAME|ID | --revision ID] [--format mid|mgproj|json] [--overwrite] [--json]
midigenesis_ws command DIR --request FILE|-        (mg.workspace.command/1; response JSON on stdout)
```

`--format` defaults from the extension of `--out` (`.mid`/`.midi`, `.mgproj`, `.json`).

## Exit codes

| Code | Meaning |
|---|---|
| 0 | ok |
| 2 | usage (unknown subcommand, missing or bad option) |
| 3 | I/O (missing directory, not a workspace, cannot open, cannot write export) |
| 4 | parse (malformed or oversized request JSON) |
| 5 | validation (validate found problems; corrupt version content) |
| 6 | export failure (encoding) |
| 7 | refused (ws.service.stale, ws.service.locked, ws.service.not_permitted, read-only, project held by another session, busy, existing export target, target inside workspace, create on non-empty directory) |

Refusals print `error: <code>: <one sentence>` on stderr (with `--json`: `{"ok":false,"error":{"code","message"}}` on
stdout). `command` always prints the contract response document; its exit code is 0 when `ok` is true, otherwise
mapped from the error code as above.

## Locking

| Subcommand | Open | Lock |
|---|---|---|
| info, history, validate, export | read-only | none (lock holder only diagnosed by a non-blocking probe that never writes the lock file) |
| command (read commands) | read-only | none |
| command (branch.create, change.commit, revision.restore, checkpoint.create) | writable | acquired; held -> exit 7 naming the holder app/version/start time |
| create | writable (new) | acquired; released at exit |

## JSON output (`--json`)

- info: `{"ok":true,"workspace":{"id","title","schemaVersion","appVersion","createdAt"},"branches":[branchToJson...],
  "latest":{"sequence","id","author","createdAt","branch"},"inUse":bool,"holder":{"app","appVersion","startedAt"}|null}`
- history: `{"ok":true,"branch":name,"revisions":[revisionToJson...]}`
- validate: `{"ok":bool,"branches":n,"versionsChecked":n,"problems":[text...]}`
- export: `{"ok":true,"revision":id,"scoreHash":h,"format":f,"bytes":n}` (path not echoed)
- create: `{"ok":true,"workspace":id}`

## midigenesis_ws_mcp (P3)

```text
midigenesis_ws_mcp --workspace DIR [--grant-propose] [--verbose|--quiet]
```

Local stdio MCP server (same protocol as `midigenesis_mcp`) that binds the workspace for `song.*` tools. Without
`--grant-propose` the workspace is opened read-only and no lock is taken; with it the lock is acquired (held -> exit 7
before serving) and `candidate.write` is granted.
