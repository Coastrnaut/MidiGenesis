---
description: "Task list for MG-2363 one-region exemption and per-route honesty checks"
---

# Tasks: MG-2363 one-region exemption and per-route honesty checks

**Input**: `specs/2363-mg-2363-extends-mg-192-evaluation-tools/` (plan, spec, research, data model, contract)

**Tests**: requested (backlog.r8_090.ac01, ac02; SC-002 plants).

## Phase 1: Setup

- [X] T001 Register `mg_test_program(mg_core_tests mg2363_evaluation_routes_check core_standalone/mg2363_evaluation_routes_check.cpp)` linked to mg_mcp and tests backlog.r8_090.ac01 and ac02 (PASS_REGULAR_EXPRESSION `mg2363_evaluation_routes_check acNN: OK`, TIMEOUT 600) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write the in-process server harness (workspace sessions on a temp root, tools/call, open helper; as in core_standalone/mcp_usability_check.cpp) and the planted MGL songs (a two-section song with a deviating bar range; a sparse one-track song) in tests/core_standalone/mg2363_evaluation_routes_check.cpp

## Phase 3: User Story 1 - one-region exemption (P1)

**Independent Test**: ac01.

- [X] T003 [US1] Parse `exempt` in diagnose (src/mcp/tools/evaluation_tools.cpp): either from_bar/to_bar ("int 1..100000", from_bar <= to_bar) or section ("string 1..64", must exist), never both or neither; refusals code mcp.evaluate.exempt with path /exempt or /exempt/section and no figures
- [X] T004 [US1] Leave out flagged slices with start_bar >= from_bar and end_bar <= to_bar before max_flagged, keep flagged_total, add `exempted` {from_bar, to_bar, section, count} only when exempt is given; add the `exempt` input and `exempted` output to the diagnose schema in src/mcp/tools/evaluation_tools.cpp
- [X] T005 [US1] Write ac01 in tests/core_standalone/mg2363_evaluation_routes_check.cpp: bars exemption removes inside findings and counts them; an overlapping finding stays; section exemption equals its bars; default output equals the output before the change (no `exempted` key, same dump as a second default call); refusals; phrase findings present on the sectioned song

## Phase 4: User Story 2 - per-route checks (P1)

**Independent Test**: ac02.

- [X] T006 [US2] Write ac02 in tests/core_standalone/mg2363_evaluation_routes_check.cpp: one function per route (evaluate.gate, metrics, diagnose, compare, uncertainty, adherence) on the sparse song, each printing `route <tool>: unknown-value <ok|FAIL>, aesthetic <ok|FAIL>` per spec FR-005, with a non-empty unknown set for the four measuring routes taken from analysis::computeSymbolicMetrics

## Phase 5: Polish

- [X] T007 Build mg_core_tests and midigenesis_mcp; regenerate the MCP catalogue golden (`cmake -DREASON="MG-2363 diagnose exempt" -DCLASS=mcp -P cmake/goldens_update.cmake`) and check its diff holds only the diagnose change
- [X] T008 Run backlog.r8_090.ac01/ac02, test_mcp_evaluation, core.mcp_usability_standalone, mcp.stdio_*, governance.interface_index and governance.r6_test_honesty
- [X] T009 Plants: exemption ignored (ac01 fails); a number for an unknown metric in evaluate.metrics, and the assessment removed from evaluate.uncertainty (ac02 fails naming that route); restore after each
- [X] T010 Remove specs/2363-mg-2363-extends-mg-192-evaluation-tools/RESUME.md in the last commit

## Dependencies

T001, T002 -> US1 (T003 -> T004 -> T005) -> US2 (T006, same test file) -> Polish.

## Parallel Example

T003/T004 (tool source) and T006 (test file) can be written in parallel.

## Implementation Strategy

MVP: US1. Then US2, then Polish.
