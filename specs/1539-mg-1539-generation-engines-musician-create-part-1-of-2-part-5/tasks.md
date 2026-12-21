# Tasks: Every lead engine follows the chords

**Tests**: written and compiled, never run (owner 2026-12-12). T007 is the deferred run.

## Phase 1: User Story 1 (P1) MVP

- [X] T001 [US1] Declare `isLeadEngine` and `runFollowingChords` in `include/midigenesis/generators/math.h` (contract)
- [X] T002 [US1] Implement them in `src/generators/melody.cpp`; no engine or registration change (FR-001..FR-006)
- [X] T003 [P] [US1] Write `tests/core_standalone/lead_chord_follow_check.cpp` (scenarios 1-5) and register `backlog.cap_0180.ac05_every_lead_engine_follows_chords` in `tests/generators/CMakeLists.txt` (timeout 600); compiles

## Phase 2: Requests and polish

- [X] T004 Post the default decision, the switch request and audit rows in docs/lab/macos.md
- [X] T005 Build both macOS trees with warnings as errors
- [X] T006 Read the whole diff
- [x] T007 Deferred to the owner's final test run: run the test; until then "written, not run" (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T008 Compile option `followChords` in `include/midigenesis/mgl/compiler.h` / `src/mgl/compiler.cpp` (lead-engine cells: chord_snap = 1 when declared, then the strong-beat snap; fallback sections untouched) and `--follow-chords` on `midigenesis mgl compile` (`src/cli/mgl_cli.cpp`)
- [X] T009 MCP `generator.run` `follow_chords` (`src/mcp/tools/generator_tools.cpp`): `gen::runFollowingChords` for lead engines, refusal `mcp.generator.not_lead_engine` otherwise, provenance `follow_chords`; MCP catalog row updated
- [X] T010 Tests (written and compiled, not run): `cli.mgl_follow_chords_flag` (`tests/cli/follow_chords_flag.cmake`, `tests/cli/CMakeLists.txt`) and slot `followChordsSwitch` in `tests/unit/test_mcp_generators.cpp` (CTest `test_mcp_generators`); spec scope note states the opt-in and the within-a-fourth exception
