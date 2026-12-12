# Tasks: Every lead engine follows the chords

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [ ] T001 [US1] Declare `isLeadEngine` and `runFollowingChords` in `include/midigenesis/generators/math.h` (contract)
- [ ] T002 [US1] Implement them in `src/generators/melody.cpp`; no engine or registration change (FR-001..FR-006)
- [ ] T003 [P] [US1] Write `tests/core_standalone/lead_chord_follow_check.cpp` (scenarios 1-5) and register `backlog.cap_0180.ac05_every_lead_engine_follows_chords` in `tests/generators/CMakeLists.txt` (timeout 600); compiles

## Phase 2: Requests and polish

- [ ] T004 Post the default decision, the switch request and audit rows in docs/lab/macos.md
- [ ] T005 Build both macOS trees with warnings as errors
- [ ] T006 Read the whole diff
- [ ] T007 Deferred to the owner's final test run: run the test; until then "written, not run"
