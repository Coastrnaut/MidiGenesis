# MG-626 regenerated MCP fixtures: why

Regenerated with `python -I tests/scripts/mcp_refresh_goldens.py <core Release midigenesis_mcp.exe> 0.1.0` and
`midigenesis_mcp --print-catalog > docs/mcp/tool-catalog.md`.

- `tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl`, `modern_2026-07-28.expected.jsonl`: only the
  `tools/list` line changed: two new built-in tools (`mgl.compile_candidate`, `evolve.refine_keep`) and the documented
  transaction operations in the `transaction`/`patch` input descriptions of `candidate.create`, `edit.preview` and
  `edit.apply`. No other line changed. `resources_2026-07-28.expected.jsonl` is unchanged.
- `docs/mcp/tool-catalog.md`: tool contracts 71 -> 73, distinct operations 66 -> 68, two new rows.
- `song.export` is registered only by song-workspace hosts (`registerSongWorkspaceTools`), so it is not in the built-in
  catalog or the stdio goldens (same as `song.propose`).
- Per-role in-app tool subsets (MG-611) are unchanged: the new tools are not added to any role.

## After merging main (MG-622 guards, MG-619 lint, lead fixture refresh)

The two interop goldens were taken from main and then regenerated from the actual stdout the failing `mcp.stdio_legacy` /
`mcp.stdio_modern` tests wrote (`build/windows-msvc-core/tests/mcp_actual_output.jsonl`, serverInfo version replaced by
`@VERSION@`), not hand-merged. The diff against main is again only the `tools/list` line (the two new tools and the
documented operation text). The catalog was regenerated with `--print-catalog` (73 contracts, 68 distinct operations).
