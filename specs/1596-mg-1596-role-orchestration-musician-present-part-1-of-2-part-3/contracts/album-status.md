# Contract: `studio auto album-status` (MG-1596)

`studio auto album-status --project P --album-run N --json` -> the album loop view of album run N. Exit 0; unknown run ->
`orch.auto.run_unknown` (exit 5); missing or bad --album-run -> `studio.usage.run` (exit 2). Read-only.
