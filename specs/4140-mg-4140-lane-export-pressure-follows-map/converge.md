# Outside converge: MG-4140
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged (tasks.md unchanged; its earlier Phase 6 Convergence, T012, is the author's and stays)

Chains used below:
- CLI: `midigenesis lanes ...` src/cli/main.cpp:3777 -> `runLanesCommand` src/cli/lanes_cli.cpp:476, `export` :499 ->
  `cmdExport` :352 -> `buildLaneSong` :375 -> src/export/lane_export.cpp:507 -> `joinControls(..., from)` :602 ->
  `joinControls` :410, key map :421 (`keyMapOf` :258-266, word entries first), pressure key rewritten :422-424.
- MCP: tool `export.lanes` registered src/mcp/tools/export_tools.cpp:352 -> handler `buildLaneSong` :157 -> the same
  lane_export.cpp chain.

Gate tests (all tier_gate, Passed in gate 2): core.lane_pressure_follows_map (tests/core_standalone/lane_pressure_check.cpp),
mcp.lanes_pressure (tests/core_standalone/mcp_lanes_pressure_check.cpp), core.lane_note_maps, core.lane_export,
cli.lanes.export, cli.lanes.layouts.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | CLI and MCP chains above; lane_export.cpp:258-266, :421-424 | yes | core.lane_pressure_follows_map (lane_pressure_check.cpp:72-73 36->24 with 40, 90; :92-95 word entries) (tier_gate) | Passed | none (the exported file; report unchanged by design) | n/a | - |
| FR-002 | lane_export.cpp:423 (only keys found in the map) | yes | core.lane_pressure_follows_map (:74 key 38 stays, :80 unmapped lane keeps keys) | Passed | none | n/a | - |
| FR-003 | lane_export.cpp:421 (empty key map without a note map) | yes | core.lane_pressure_follows_map (:104-106); mcp.lanes_pressure (:177-178, SHA-256 equal to the base build fb5dd0b012's, recorded at :32-33) | Passed | none | n/a | - |
| FR-004 | lanes_cli.cpp:375 and export_tools.cpp:157 share `buildLaneSong` | yes | mcp.lanes_pressure (command run, `export.lanes` tool bytes == command bytes, read back with key pressure on 24, key switch, 1 note out of range) | Passed | the range report of the command (count of notes out of range) | mcp.lanes_pressure (outOfRange == 1) | - |
| FR-005 | test-only by nature (planted export) | n/a (test requirement) | core.lane_pressure_follows_map PF-1 (:86); mcp.lanes_pressure PF-2 (:154-169), PF-3 (:179-182) | Passed | n/a | n/a | - |
| SC-001 | as FR-001 | yes | core.lane_pressure_follows_map (:72-73, :101 merged keys keep 3 events); mcp.lanes_pressure (`kickPressureFollows`) | Passed | n/a | n/a | - |
| SC-002 | as FR-005 | n/a | as FR-005 | Passed | n/a | n/a | - |
| SC-003 | as FR-003 | yes | core.lane_note_maps, core.lane_export, cli.lanes.export, cli.lanes.layouts (existing, unchanged); mcp.lanes_pressure base SHA | Passed | n/a | n/a | - |

## Gaps
None.
