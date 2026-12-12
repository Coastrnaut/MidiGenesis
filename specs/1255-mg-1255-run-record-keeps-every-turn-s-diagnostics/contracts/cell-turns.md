# Contract: `turns` in benchmark cell records (MG-1255)

- Written by `reportToJson` for cells with at least one turn; never for offline arms.
- Read back by the report reader; a report without `turns` reads as no turns.
- Example: a cell repaired once: turns[0] {turn 1, kind first, accepted false, diagnostics ["<line>:<col>:
  mgl.compile.engine_failed: ..."], diagnostic_count 1}; turns[1] {turn 2, kind repair, accepted true, diagnostics [],
  diagnostic_count 0}.
