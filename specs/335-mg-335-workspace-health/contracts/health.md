# Contract: workspace health (MG-335)

```text
midigenesis_ws health DIR [--min-free-mb N] [--json]
```

- Opens read-only, no lock, never writes. Reports integrity, last commit, free space versus margin (default 64 MiB),
  read-only cause and whether writes are allowed, with one action per issue.
- Exit: 0 writes allowed; 5 integrity problems or unknown; 7 writes refused for space, read-only or other reasons;
  3 not a workspace.
- `--json`: `{"ok":bool,"integrity":"ok|problems|unknown","problems":[...],"lastCommit":{...}|null,
  "freeBytes":n|null,"minFreeBytes":n,"readOnly":"none|held_by_other_session|opened_read_only|file_not_writable",
  "writesAllowed":bool,"issues":[{"code","message","action"}]}`.

Write paths of `midigenesis_ws` (`command` write commands, `import`) accept `--min-free-mb N`; before writing they run
the full integrity check and wrap the store in `HealthGuardedStore`. Refusals: `ws.health.corrupt` (exit 5),
`ws.health.integrity_unknown` (5), `ws.health.low_space` (7), `ws.health.save_failed` (7).

Each command-line invocation is its own session: it re-checks integrity and free space when it opens the workspace,
so a sticky save failure lasts for the process that saw it (a long-running host such as the studio keeps one guard
for the whole session and must call `recheck`).

Library: see plan.md "Design" (`midigenesis/workspace/health.h`). The guard does not wrap the write transaction: it
gates `write()`, remembers a sticky error from a failed inner `write()`, and hosts report every write outcome with
`observe(error)` / `watch(result)` (so the storage port can grow without changing the guard).
