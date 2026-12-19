# Research: MG-3751

- **Decision**: Positions are produced in the core, lines in the CLI. **Rationale**: only the CLI has the request
  text; MCP callers get the same positions. **Alternatives**: line numbers in the core (rejected: the core sees parsed
  JSON only).
- **Decision**: The note index is found by matching the refused row against the entry's notes (first equal note).
  **Rationale**: rows are sorted after reading; a lookup keeps the reading code unchanged. Equal duplicate notes give
  the first one, which is the same note in content.
- **Decision**: A small position scanner in the CLI walks the request text (strings with escapes, objects, arrays) and
  returns the line where the value at a path starts. **Rationale**: no change to the shared Json parser.
- **Decision**: The help example uses `scopes` with the notes and `source_sha256` from `chart-extract ... --boundary-policy
  preserve` (its `request.notes` and `request.source_sha256`). **Rationale**: one section, no crossing notes to copy.
- Existing tests: `cli.chart_replace` matches only codes and `BASS pitch 100.*absolute tick` for overlaps; unchanged.

- Before (T001, main before the change): `source` in the request: exit 2 "supply the parent with --base" (no line); a
  missing or stale `source_sha256`: `[chart.replace.stale] The parent bytes differ from source_sha256` (missing and stale
  read the same, no parent SHA); a changed parent crossing note: `[chart.replace.crossing] ... crosses a section boundary
  and is not a crossing note of the parent` (no entry position, line or note to send); a left-out crossing note:
  `The parent's crossing note ... is missing` (no position or note to send).
