# MG-627 regenerated MCP fixtures: why

Regenerated from actual server output, not hand-merged:
`python -I tests/scripts/mcp_refresh_goldens.py <core Release midigenesis_mcp.exe> 0.1.0` (server version replaced by
`@VERSION@`) and `midigenesis_mcp --print-catalog > docs/mcp/tool-catalog.md`.

- `tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl` (line 3) and `modern_2026-07-28.expected.jsonl` (line 2):
  only the `tools/list` line changed: the new built-in tool `metrics.styles`; new optional inputs (`evaluate.metrics`
  track/section/from_bar/to_bar/compact, `evolve.search` compact); new output schema fields (score.summary index/id/
  active_sections, score.sections active_tracks, score.harmony roman_source, evaluate.metrics scope/compact/band_degenerate
  and the relaxed item `required` list, evaluate.diagnose track_name, evaluate.compare a_score/b_score/a_value/b_value,
  evolve.rank and evolve.search objective score/metric_value, evolve.search genome regions/rejected_gene/compact/
  individuals_omitted); updated descriptions of the changed tools. No other line changed.
- `resources_2026-07-28.expected.jsonl`: unchanged.
- `docs/mcp/tool-catalog.md`: tool contracts 73 -> 74, distinct operations 68 -> 69 (`metrics.styles`), new input names
  for `evaluate.metrics` and `evolve.search`.
- Per-role in-app tool subsets (MG-611) are unchanged; `metrics.styles` is not added to any role.
- No MGL, MIDI or corpus fixture hash changed; the calibration data is unchanged.
