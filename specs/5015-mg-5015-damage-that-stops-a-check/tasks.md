---
description: "Task list for MG-5015: damage that stops a check is named, and a stopped change can be put right"
---

# Tasks: Damage that stops a check is named, and a stopped change can be put right

**Input**: `specs/5015-mg-5015-damage-that-stops-a-check/` (spec.md, plan.md, research.md, data-model.md, contracts/song-check.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_5015.ac01` and `ac02` in `tests/cli/CMakeLists.txt` and `backlog.mg_5015.ac03` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Declare the telling check and the call that takes a stopped change back in `include/midigenesis/workspace_qt/sqlite_store.h`; say there who keeps the strict check (FR-001, FR-002, FR-004)

## Phase 3: User Story 1 - All damage is named (P1, MVP)

**Goal**: damage that stops a check is a finding for the person and still an error for whoever guards data. **Independent test**: `ctest -R "mg_5015.ac01|workspace_backup|workspace_restore"`

- [ ] T003 [US1] Test `damageThatStopsACheck` (destroyed page, missing table; health, validate, backup, the check before a write) in `tests/cli/ws_provider/test_mg4909_older_format.cpp`. Plants p1 and p2 turn it red
- [ ] T004 [P] [US1] Extend `tests/core_standalone/workspace_backup_check.cpp` with a check that ends with `ws.store.corrupt` or `ws.store.sql`: same code, nothing left. Plants p5 and p6 turn it red
- [ ] T005 [P] [US1] The same for a restore in `tests/core_standalone/workspace_restore_check.cpp`. Plant p6 turns it red
- [ ] T006 [US1] Add the telling check beside the strict one in `src/workspace_qt/sqlite_store.cpp` (FR-001, FR-002)
- [ ] T007 [US1] Use it in `health` and `validate` in `src/cli_ws/ws_cli.cpp` and in the studio's check in `src/gui/document.cpp` (FR-001)

## Phase 4: User Story 2 - A song left in a stopped change can be used again (P1)

**Goal**: advice that helps, and a studio that opens the song. **Independent test**: `ctest -R "mg_5015.ac02|mg_5015.ac03"`

- [ ] T008 [US2] Test `stoppedChangeIsNamed` (five reading commands, both formats, then `backup`; also the installed program itself) in `tests/cli/ws_provider/test_mg4909_older_format.cpp`. Plant p3 turns it red
- [ ] T009 [US2] Test `stoppedChangeOpens` in `tests/gui/test_mg4049_damaged_song_guard.cpp`. Plants p3 and p4 turn it red
- [ ] T010 [US2] Give the state its own code in `src/workspace_qt/sqlite_store.cpp`, let a writing open go on, and add the call that takes the change back (FR-003, FR-004, FR-005)
- [ ] T011 [US2] Answer with exit code 7 in `src/cli_ws/ws_cli.cpp` and `src/cli/studio/studio_core.cpp` (FR-003)
- [ ] T012 [US2] Take the change back under the lock and check again when the studio opens a song, in `src/gui/document.cpp` (FR-004)

## Phase 5: Polish

- [ ] T013 [P] Describe both answers in `docs/cli/README.md` (FR-006)
- [ ] T014 Build the targets of `quickstart.md` and run its test selection green
- [ ] T015 Run the six plants of `quickstart.md` and record the red tests of each (SC-005)

## Dependencies

T002 before both stories. The stories don't depend on each other. T014 before T015.
Parallel: T004 and T005; T013 at any time.

## Implementation strategy

US1 is of use by itself. US2 needs nothing from it but shares the store file, so both join together.
