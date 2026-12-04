# Contract: `midigenesis_ws merge` and `midigenesis_ws promote` (MG-654)

```
midigenesis_ws merge   DIR --from SOURCE --into TARGET [--base TOKEN --apply] [--min-free-mb N] [--json]
midigenesis_ws promote DIR --candidate REV --hash HASH --into TARGET [--base TOKEN --apply] [--min-free-mb N] [--json]
```

- SOURCE: branch name or id, revision id or named version. TARGET: branch name or id (required, never defaulted).
- Without `--apply`: read-only preview, exit 0 (also when conflicts are listed), workspace files unchanged.
- `--apply` requires `--base` (the target token reviewed); takes the project lock and the health guard.
- `--json` prints the report of data-model.md with `"ok"`; errors print `{"ok":false,"error":{"code","message"}}`.

| Situation | Diagnostic | Exit |
|---|---|---|
| success (preview or apply) | - | 0 |
| missing `--into`/`--from`/`--candidate`/`--hash`, `--apply` without `--base`, unknown option | ws.cli.usage | 2 |
| unknown source / branch | ws.merge.unknown, ws.service.branch | 2 |
| malformed token | ws.bridge.token | 2 |
| no common ancestor | ws.merge.no_ancestor | 5 |
| incoming already contained | ws.merge.nothing | 7 |
| conflicts remain (incl. locked, plan) | ws.merge.conflicts | 7 |
| target moved since `--base` | ws.service.stale | 7 |
| locked material changed | ws.service.locked | 7 |
| change inside a locked region (preview or apply) | ws.merge.locked | 7 |
| wrong candidate hash | ws.promote.hash | 7 |
| not an assistant candidate | ws.promote.candidate | 7 |
| workspace in use | ws.cli.in_use | 7 |

Refusals write nothing. No new exit code.
