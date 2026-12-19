# Data Model: MG-3742

- **Unplayed-control finding**: a reader diagnostic (code, severity warning, line, message) whose code is one of the five
  codes in research.md.
- **Unplayed-control count**: total and per code, in the fixed code order; computed from one list of reader diagnostics.
- **Export summary**: `midi-export: warnings=<W> unplayed_controls=<U>[ (<code>=<n> ...)]`; W = printed warning lines
  (reader warnings + problem lines of severity warning + tolerated errors under `--legacy-reader`).
- **Lint report (JSON)**: `{"schema":"mg.chart.lint/1","source_sha256":S,"unplayed_controls":U,"findings":[{"code","line","message"}]}`,
  findings in source line order, then code order.
