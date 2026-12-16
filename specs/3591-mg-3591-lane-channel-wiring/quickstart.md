# Quickstart: MG-3591 (no provider calls)

1. Build Release via the build token.
2. `ctest --preset agent-ninja-release -R "core.export_planned|midi.import_source_routes|mcp.lane_id_fields|cli.export_ports|core.lanes|core.lane_round_trip"`.
3. Expected: contract rows pass; all existing export goldens unchanged; `studio chart corpus` on the proof A corpus still
   reports 400/400 (run by the lead, read-only).
