# Tasks: Every command that writes a song checks all locks before saving

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/lock-refusal.md](contracts/lock-refusal.md)

Tests are written and compiled. They run in the one full test run, not before.

## Phase 1: Setup

- [x] T001 Keep a copy of the program from before this feature outside the build folder, for T018

## Phase 2: Foundational

- [x] T002 Write `checkLocksBeforeSaving` in `include/midigenesis/orchestration/lock_check.h` and `src/orchestration/lock_check.cpp`: one part per touched lock, code `locks.refused` (FR-001, FR-002, FR-008)
- [x] T003 Write part 1 of `tests/core_standalone/locks_before_saving_check.cpp`: the function for each kind of lock, the words of each part, controller events, bends, programs and chords in locked bars, lost and unreadable region locks, more than eight parts, no lock (FR-002, FR-008, FR-009); register it in `tests/cli/CMakeLists.txt` (written, not run)

## Phase 3: User Story 1 - A locked part is never changed by a command (P1)

**Goal**: every command refuses, names the lock and writes nothing. **Independent test**: one song with one lock of each kind, each command.

- [x] T004 [US1] Add the helper for a refusal in `src/cli/main.cpp` and use it in `pipeline --project --out` (FR-004)
- [x] T005 [US1] Use the check in `mgl patch` before the plan is written, and in its dry run, in `src/cli/mgl_cli.cpp` (FR-005, FR-006)
- [x] T006 [US1] Use the check in `mgl compile --base` before the MIDI file is written, in `src/cli/mgl_cli.cpp` (FR-007)
- [x] T007 [US1] Carry the region locks of the base over, and keep the numbers of equal notes in locked bars, in `src/mgl/compiler.cpp` (FR-007)
- [x] T008 [US1] Use the check in `createCandidate` in `src/mcp/workspace.cpp` and in the preview in `src/mcp/tools/edit_tools.cpp` (FR-001, FR-005)
- [x] T009 [US1] Turn down such individuals in `evolve.search` (`src/mcp/tools/evolution_tools.cpp`) and use the same words in `src/mcp/tools/authoring_tools.cpp` (FR-001)
- [x] T010 [US1] Write part 2 of `tests/core_standalone/locks_before_saving_check.cpp`: `pipeline`, `mgl patch` (with dry run, both files untouched) and `mgl compile --base` against each kind of lock (SC-001) (written, not run)
- [x] T011 [US1] Write MCP cases in `tests/unit/test_mcp_edit.cpp` and `tests/unit/test_mcp_evolution.cpp`: each kind of lock, preview like apply, no candidate stored (SC-001) (written, not run)

## Phase 4: User Story 2 - A feel around the locked part (P1)

**Goal**: `beat-feel` keeps locked bars and works on the rest. **Independent test**: a track with notes before, in and after locked bars.

- [x] T012 [US2] Keep notes that sound in locked bars and move none into them, in `cmdBeatFeel` of `src/cli/main.cpp`; print the number; then the shared check (FR-003)
- [x] T013 [US2] Test it in part 2 of `tests/core_standalone/locks_before_saving_check.cpp`: note across the border, note that would move in, region lock on this track and on another one, locked note, locked track (FR-003) (written, not run)

## Phase 5: User Story 3 - Songs without locks are as before (P1)

**Goal**: not one byte differs. **Independent test**: ten songs, old and new program.

- [x] T014 [US3] Test in `tests/core_standalone/locks_before_saving_check.cpp` that each command writes a song without locks, and that export and conversion of a song with locks are not refused (FR-009) (written, not run)
- [x] T015 [US3] Say in `docs/cli/README.md` what the commands do with locks, and that `song-from-source` does not carry over the locks of its source (FR-010)

## Phase 6: Polish

- [x] T016 Say it in the MCP documentation and in the descriptions of the tools where they speak of locks
- [x] T017 Compile the touched targets in Release without a warning
- [x] T018 Compare ten songs without locks, old program and new program, byte by byte, by hand (SC-002)

- [x] T019 Compare tempo, metre and key in locked bars in `src/orchestration/lock_check.cpp`; test it for the function, for `mgl compile --base` in another key, and that `beat-feel`, `pipeline` and `mgl patch` keep all three (FR-008) (written, not run)

## Dependencies

T002 before all others. T004 to T009 and T012 are independent of each other, except that T004 comes before T012 (same helper). T010, T011, T013 and T014 follow the code they test. T018 comes last.

## Strategy

The function first, then one command after the other; each is complete by itself.

## Phase 7: Convergence

- [x] T020 Use the shared check in `evolve.refine` before it stores its result (`src/mcp/tools/evolution_tools.cpp`) per FR-001, FR-008 (partial)
- [x] T021 Test `mgl.compile_candidate` on a session song with a locked section and with a region lock in `tests/unit/test_mcp_edit.cpp` per SC-001 (partial) (written, not run)
- [x] T022 Put what to do before the list of locks, so that a cut MCP answer still says it (`src/orchestration/lock_check.cpp`) per FR-002 (partial)

## Phase 8: After the second read

- [x] T023 Compare a locked section with any equal section, not with the first of that name, in `src/orchestration/state.cpp`; name every locked one that changes in `src/orchestration/lock_check.cpp` (FR-011)
- [x] T024 Compare controller values, bends, pressure and program changes in force at the start of locked bars in `src/orchestration/lock_check.cpp` (FR-008)
- [x] T025 Test both, and a one-beat first bar beside a locked section, in `tests/core_standalone/locks_before_saving_check.cpp`; two sections of one name in the workspace in `tests/core_standalone/section_lock_notes_check.cpp` (FR-008, FR-011) (written, not run)
- [x] T026 List the other places that look a section up by its name in `spec.md`
- [x] T027 Leave a controller that the locked bars set on their first beat to the comparison of their material, and give compiling a plan its own words (`src/orchestration/lock_check.cpp`, `src/cli/mgl_cli.cpp`, `src/mcp/tools/authoring_tools.cpp`), with tests (FR-008) (written, not run)
