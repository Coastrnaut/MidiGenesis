# Quickstart: MG-3596

Build Release, then run:

```text
ctest --preset agent-ninja-release -R "^(core\.chart_patch|core\.chart_repair|cli\.studio\.chart_patch|mcp\.chart_patch)$"
```

Expected: all pass. `core.chart_patch` prints one line per staging case (code or `staged`) and the Apply cases.
`core.chart_repair` prints one line per captured-reply scenario with its outcome and request count (never more than 2).
