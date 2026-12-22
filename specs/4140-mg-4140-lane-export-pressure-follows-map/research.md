# Research: MG-4140

- Re-check of the fault (refutation attempt): not cured on fb5dd0b012. `joinControls` (lane_export.cpp:413-414) pushes `e` unchanged; nothing else touches PolyPressure in the lane export. Fault is real.
- Decision: remap inside `joinControls` per part, before the course comparison. Rationale: two parts whose pressure differs only before mapping compare as the moved events; the course rule stays the same. Alternative: remap after joining (loses which part an event came from).
- Decision: one shared `keyMapOf` for notes and pressure. Rationale: same entry choice (FR-001); `mapKeys` keeps its behaviour.
- Decision: byte proof with the base build. Rationale: the gate of batch P builds fb5dd0b012, the base of this branch; its `midigenesis` (copied out first) exports the fixture to `industrial-26` (no maps), and that SHA-256 is a constant in the test.
- Decision: MGL fixture (MCP lists only .mgl projects, src/mcp/workspace.cpp:144). Grammar unchanged.
