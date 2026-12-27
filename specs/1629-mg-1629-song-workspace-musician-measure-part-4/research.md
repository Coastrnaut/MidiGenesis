# Research: MG-1629

- Decision: estimate from what the store already measures (MG-389/3813 kinds), the renders computed in memory (exact),
  and attached file sizes, plus a records allowance. Rationale: no backup is written to estimate (FR-001 writes nothing);
  renders are cheap and exact. Alternative: write the backup to a scratch folder and measure (rejected: writes files,
  slow on large songs).
- Decision: the allowance is a calibrated base plus 1/16 of the content. Rationale: the backup database adds pages,
  events and revision rows to the content bytes. Risk: if a test song misses the 25% bound, the implementer recalibrates
  the documented base constant, never the bound.
- Decision: the result key only, not the manifest. Rationale: FR-005; the manifest is a written export file.
- Decision: the test links the SQLite store (tests/workspace_cli.cmake). Rationale: only it writes a real archive to
  compare against; the estimate itself stays in mg_core.
