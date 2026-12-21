# Tasks: Compile a chord-following lead as a candidate and gate it over the tool server

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/journey.md](contracts/journey.md)

## Phase 1: User Story 1 (P1), write, compile, gate

**Goal**: the journey works for every motif and phrase engine. **Independent test**: `mcp.chord_snap_candidate_gate`.

- [x] T001 [US1] Write the journey in `tests/core_standalone/mcp_chord_snap_gate_check.cpp` and register `mcp.chord_snap_candidate_gate` in `tests/workspace_bridges.cmake`: every engine of the categories motif and phrase, with and without `chord_snap`; candidate stored, gate passes, same revision, nothing in the project folder, no path argument (FR-001, FR-002, FR-005, SC-001)
- [x] T002 [US1] In the same file: the share of chord tones on beats 1 and 3 from the notes the server returns, on against off, at least 85% on; planted: the plan without the parameter does not reach the result; a gate that must fail (a required role that is missing, a wrong length) names the condition (FR-003, SC-002, SC-004)

## Phase 2: User Story 2 (P1), nothing is stored without permission or with a wrong plan

**Goal**: safe refusals. **Independent test**: the same test.

- [x] T003 [US2] In the same file: no permission, an engine without `chord_snap`, a value above 1, an unknown candidate id at the gate; the answer names the cause and the list of candidates stays empty (FR-004, SC-003)

## Phase 3: Proof

- [x] T004 Build and run the tests of `quickstart.md` and the MCP suite; the tool list and schemas are unchanged (`governance.interface_index`); record results here (FR-006)

## Dependencies

T001, T002, T003 in one file and in this order. T004 last, with a build token. No task is parallel.

## Implementation strategy

The journey first. Product code changes only if a step fails; each such change is then named here.

Results 2026-12-21 on the merged branch: mcp.chord_snap_candidate_gate (29 engines, strong-beat chord tones 0.956 on, 0.586 off), core.mcp_authoring_standalone, core.chord_aware_engines and the MCP suite passed; tool list and schemas unchanged (interface index 0 defects).
