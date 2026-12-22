# Research: MG-1831

- Decision: reuse `mgl::formatDiagnostic`. Rationale: the plan checker already prints this form and it sanitizes text (MG-166). Alternative:
  a new formatter in the reader (rejected: two forms).
- Decision: check sources with `is_regular_file` before the format. Rationale: the AC needs `not_found` for any extension; the same check
  exists for other commands (ws_cli.cpp:803). Alternative: map `ws.import.read` with `io.open` to not_found (rejected: misses the
  unknown-extension case, which never reads).
