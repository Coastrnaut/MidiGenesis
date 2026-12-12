# Deviations E06

- E06 method note: the entry's 'each principal separately' secondaries are the 150-pair halves of the primary (locks on) and of the locks-off condition; the entry's 300 pairs per secondary condition are the locks-off and the disjoint conditions (lead decision, spec Clarifications).
- E06 method note: the entry gives no size for overlapping proposals and RT-C07-2; the frozen case set has 60 overlapping (locks on) and 30 RT-C07-2 pairs (locks off), half per principal.
- E06 method note: workspaces are created with `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203` (ctx.workspace_import, as E60); the MCP principal reaches the host through the runner's ctx.mcp (one `midigenesis_ws_mcp --workspace DIR --grant-propose --grant-merge main` process per call batch, every tool call in attempts.jsonl); the semantic merge check is the promote report's `semantic` list, never approved by script.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E06 sha256 9b8c123b92e36b4a12467b3ec386331d75d9d3d803c5b22bcdc99189f4eee6dd is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-12T08:17:51Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
