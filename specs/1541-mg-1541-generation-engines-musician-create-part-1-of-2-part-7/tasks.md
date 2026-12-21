# Tasks: Cantus harmonisation shows the candidates it rejected

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [X] T001 [US1] Declare `CounterpointReject`, `CounterpointTrace`, `generateFirstSpeciesTraced`, `counterpointTraceLines` in `include/midigenesis/theory/theory.h`
- [X] T002 [US1] Move the search into one internal function with an optional trace in `src/theory/voice_counterpoint_instruments.cpp`; `generateFirstSpecies` passes none (FR-002); implement the traced form and the lines (FR-001, FR-003..FR-005)
- [X] T003 [P] [US1] Write `tests/core_standalone/cantus_trace_check.cpp` and register `backlog.cap_0180.ac07_cantus_backtracking_shows_rejects` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [X] T004 Post requests (display, audit rows) in docs/lab/macos.md
- [X] T005 Build both macOS trees with warnings as errors
- [X] T006 Read the whole diff, checking the plain path's draw order is unchanged
- [x] T007 Deferred to the owner's final test run: run the test; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T008 MCP `melody.counterpoint` takes `show_rejects` (default false) in `src/mcp/tools/melody_tools.cpp`: it runs `generateFirstSpeciesTraced` (same draws, same counterpoint) and adds `rejected` (index, pitch, previous, rule; at most 256) and `rejected_total`; without it the result is unchanged; catalog row and the free-text boundary list updated (`out/rejected/*/rule`)
- [X] T009 Test slot `counterpointRejects` in `tests/unit/test_mcp_melody.cpp` (CTest `test_mcp_melody`): same counterpoint with and without, rejects listed and counted, none without the switch; written and compiled, not run
