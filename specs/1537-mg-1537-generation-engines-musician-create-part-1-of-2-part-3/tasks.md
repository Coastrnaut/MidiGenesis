# Tasks: Melody generation keeps fixed anchor notes

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [ ] T001 [US1] Declare `MelodyAnchor` and `anchoredMelody` in `include/midigenesis/generators/melody_search.h` (contract)
- [ ] T002 [US1] Implement them in `src/generators/melody_search.cpp` (FR-001..FR-006); search_* strategies untouched
- [ ] T003 [P] [US1] Write `tests/core_standalone/melody_anchor_check.cpp` and register `backlog.cap_0180.ac03_melody_keeps_anchor_notes` in `tests/generators/CMakeLists.txt`; compiles

## Phase 2: Requests and polish

- [ ] T004 Post requests (anchor input surface, audit rows) in docs/lab/macos.md
- [ ] T005 Build both macOS trees with warnings as errors
- [ ] T006 Read the whole diff
- [ ] T007 Deferred to the owner's final test run: run the test; until then "written, not run"
