# Research: MG-3765

- **Decision**: Kind = section name lower-cased up to the first space or digit. **Rationale**: the planted names are
  "Verse 1", "Refrain 3", "Bridge", "Breakdown", "Intro", "Out"; this groups them without a TYPE field.
  **Alternatives**: a TYPE field in the chart (rejected: a chart format change).
- **Decision**: Selector syntax `kind[N]` / `kind[last]` as in the ledger scope, not `#last` (S11's MGL proposal).
- **Decision**: Resolve in core extractChart so the CLI and MCP share it; `section` in the result stays numeric so
  chart-write and chart-replace are untouched.
- **Decision**: Refusal code `chart.extract.section` (already exit 2 in chartRefusalCode from MG-3749); numbers past the
  end keep `chart.extract.base` (exit 5) for compatibility.
- Before: `--section refrain[last]` fails with "--section needs a 1-based integer" (exit 2) and MCP has no selector.
