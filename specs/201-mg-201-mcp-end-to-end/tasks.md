# Tasks: MG-201 MCP end-to-end

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Write the scripted host tests/scripts/mcp_end_to_end.py (session steps and oracles of data-model.md; transcript output) (FR-001, FR-002, FR-003)

## Phase 2: Foundational

- [X] T002 Write the failing MG-201 step in tests/core_standalone/mcp_check.cpp (docs/mcp/end-to-end.md names `mcp.end_to_end`, `automated-session/transcript.json` and `real-client-session/claude-code-session.json`; the real-client file's CR-insensitive SHA-256 equals the hash recorded in the document); record red log .autonomy/evidence/MG-201/red-phase-build.log (CTest `mcp.end_to_end` not yet registered, document absent) (SC-001, SC-003)

## Phase 3: User Story 1 - Composing session (P1)

- [X] T003 [US1] Register CTest `mcp.end_to_end` (Python 3.10+, PASS_REGULAR_EXPRESSION "mcp_end_to_end: OK") in tests/CMakeLists.txt (FR-001, FR-002)

## Phase 4: User Story 2 - Evidence separation (P1)

- [X] T004 [US2] Write docs/mcp/end-to-end.md (scripted vs real evidence table with paths, kinds, dates, SHA-256 d322560ca85d63383c71ed2d26d5446a1dda406c189e7856e1a340caa528bf13 of the real-client file without CR; offline proof; manual recipes for Claude Code (observed) and Claude Desktop (documented only)) and link it from docs/mcp/protocol.md and docs/mcp/host-configuration.md (FR-004, FR-005)
- [X] T005 [US2] Save the gate run's transcript to .autonomy/evidence/MG-201/automated-session/transcript.json (FR-005)

## Phase 5: Polish

- [X] T006 Build Debug/Release, Release CTest `mcp`, core-only preset; save .autonomy/evidence/MG-201/feature-check.log; confirm the real-client evidence file is unchanged (`git diff --quiet` on it)

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006.

## Implementation Strategy

MVP = US1 (automated session green); then the evidence document and its hash check.
