---
description: "Task list for MG-4859: a held file is waited for, not called damaged"
---

# Tasks: A file that another program holds is waited for, not called damaged

**Input**: `specs/4859-mg-4859-held-files-wait/` (spec.md, plan.md, research.md, data-model.md, contracts/held-files.md, quickstart.md)

**Tests**: required, written before the code of 2026-12-31. A task is ticked only from a build or test log or a reader's report, which its line then names.

## Phase 1: Setup

- [ ] T001 Register `core.mg4859_held_exports` in `tests/core/CMakeLists.txt`, `backlog.mg_4859.ac01` to `ac05` in `tests/cli/CMakeLists.txt` and `ac06` to `ac08` (`ac09`: T013) in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add the scope for what a person started and the question how a file can be read now in `include/midigenesis/core/platform.h`, `src/platform/platform.cpp`, `src/platform/platform_windows.cpp` and `src/platform/platform_posix.cpp` (FR-001, FR-003, FR-004)

## Phase 3: User Story 1 - A held song is named as held (P1, MVP)

**Goal**: a held song opens, or is refused with the cause. **Independent test**: `ctest -R "mg_4859.ac0[1234678]"`

- [ ] T003 [US1] Tests `heldForAMoment`, `heldForLonger`, `heldAgainstWriting` and `onlyOnline` for the commands in `tests/cli/ws_provider/test_mg4859_held_song.cpp`
- [ ] T004 [US1] Tests `heldForAMoment`, `heldForLonger` and `onlyOnline` for the studio in `tests/gui/test_mg4859_held_files.cpp`
- [ ] T005 [US1] Add one open that waits and names the cause in `src/workspace_qt/project_lock.cpp` and `include/midigenesis/workspace_qt/project_lock.h`, and use it in `src/cli_ws/ws_cli.cpp`, `src/cli_ws/studio_host.cpp` and `src/cli_ws/mcp_main.cpp`; exit code 7 in `src/cli/studio/studio_core.cpp` (FR-001, FR-002, FR-003)
- [ ] T006 [US1] Use it for the studio's check and opening in `src/gui/document.cpp` (FR-001, FR-002, FR-006)

## Phase 4: User Story 2 - Exports get through, and a refused save says why (P2)

**Goal**: the remaining writers wait; the texts name the cause. **Independent test**: `ctest -R "core.mg4859|mg_4859.ac05"`

- [ ] T007 [US2] Test of the exports, the `.bak` copy, the texts and the old bytes in `tests/core_standalone/mg4859_held_exports_check.cpp` (FR-004, FR-005, FR-007)
- [ ] T008 [US2] Test `albumExportWaits` in `tests/cli/ws_provider/test_mg4859_held_song.cpp` (FR-004)
- [ ] T009 [US2] Use the shared folder rename in `src/export/production_midi.cpp`, `src/export/visual.cpp`, `src/cli_ws/ws_cli.cpp` and `src/workspace/backup_schedule.cpp`, and the shared wait for the `.bak` copy in `src/platform/platform.cpp` (FR-004)
- [ ] T010 [US2] Keep the reason in the texts of `src/core/project.cpp` and `src/midi/smf.cpp` (FR-005)

- [ ] T013 [US2] Test `aSaveThatGivesUpLosesNothing` in `tests/gui/test_mg4859_held_files.cpp`, registered as `backlog.mg_4859.ac09` in `tests/qt/CMakeLists.txt` (FR-005, scenario 6)

## Phase 5: Polish

- [ ] T011 [P] Name the two refusals with their exit codes in `docs/cli/README.md` (FR-008)
- [ ] T012 Build the targets of `quickstart.md` and run its test selection green

## Dependencies

T002 before every story. US1 and US2 don't need each other.
