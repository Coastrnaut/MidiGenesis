# Tasks: Cantus harmonisation shows the candidates it rejected

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [ ] T001 [US1] Declare `CounterpointReject`, `CounterpointTrace`, `generateFirstSpeciesTraced`, `counterpointTraceLines` in `include/midigenesis/theory/theory.h`
- [ ] T002 [US1] Move the search into one internal function with an optional trace in `src/theory/voice_counterpoint_instruments.cpp`; `generateFirstSpecies` passes none (FR-002); implement the traced form and the lines (FR-001, FR-003..FR-005)
- [ ] T003 [P] [US1] Write `tests/core_standalone/cantus_trace_check.cpp` and register `backlog.cap_0180.ac07_cantus_backtracking_shows_rejects` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [ ] T004 Post requests (display, audit rows) in docs/lab/macos.md
- [ ] T005 Build both macOS trees with warnings as errors
- [ ] T006 Read the whole diff, checking the plain path's draw order is unchanged
- [ ] T007 Deferred to the owner's final test run: run the test; until then "written, not run"
