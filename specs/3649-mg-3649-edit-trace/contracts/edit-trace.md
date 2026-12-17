# Contract: edit_trace on chart results

- `midigenesis chart-morph` / `chart-write` (and MCP `chart.morph`, `chart.write`) results gain `edit_trace`
  (data-model.md). No other result field changes.
- `midigenesis chart-replace` (`mg.chart.replace.result/1`) gains `edit_trace` per entry of `scopes`. Its directive op
  is `replace` and its request_index is the scope's position.
- Directive ops: chart-morph: the strategy name, `policy`, `input_policy`, or `changes` (one per explicit change);
  chart-write: `write`; chart-replace: `replace`.
- Review rows (chart_review.py) carry `edit_trace` per block, and `occurrence_id` on indexed events and omissions.
- Coverage (coverage.py `actual`): a block with `edit_trace` is counted from it: changed fields, added, removed and the
  lead's counts and ids, all gross. Reverted and trimmed occurrences are not counted as changed fields beyond the trim
  itself. A trim counts duration only.
