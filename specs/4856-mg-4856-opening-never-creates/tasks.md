---
description: "Task list for MG-4856: opening never creates a song"
---

# Tasks: Opening never creates a song

**Input**: `specs/4856-mg-4856-opening-never-creates/` (spec.md, plan.md, research.md, data-model.md, contracts/ways-to-a-song.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: test_mg4856_opening_is_safe no. 1974, studio.mg4856_opening_is_safe no. 2467, cli.mg4856_opening_is_safe no. 4149 and backlog.mg4856.ac01 to ac07 no. 2904 to 2910 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. The red logs are of 2026-12-26, in C:/GIT/MidiGenesis-tmp/w-4856/logs. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `backlog.mg4856.ac01` to `ac06` and `studio.mg4856_opening_is_safe` in `tests/qt/CMakeLists.txt`, and `cli.mg4856_opening_is_safe` in `tests/cli/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Answer "is this a database without a song: no tables, or no song record in them" without a lock, a helper file or a write in `src/workspace_qt/sqlite_store.cpp` and `include/midigenesis/workspace_qt/sqlite_store.h` (FR-001, FR-005)
- [x] T003 (gate 32; g34d) Add the question for a folder with its three refusals, the scratch copy for a file with a journal up to 8 MB, and an open that asks it first, in `src/workspace_qt/project_lock.cpp` and `include/midigenesis/workspace_qt/project_lock.h` (FR-001, FR-002, FR-003, FR-005)

## Phase 3: User Story 1 - A song that has not arrived yet stays safe (P1, MVP)

**Goal**: the studio refuses and leaves the folder alone. **Independent test**: `ctest -R "mg4856.ac0[125]"`

- [x] T004 (gate 32; plant p1 red in all three tests, p6 red in the start with a folder; g34d) [US1] Tests `recentSongRefused`, `startWithFolderRefused` and `opensWhenItArrives` in `tests/gui/test_mg4856_opening_is_safe.cpp`. Plants p1 and p6 turn them red
- [ ] T005 [US1] Test of the real studio program on four folders without a song in `tests/qt/studio_opening_is_safe.cmake`. Plants p1, p3 and p6 turn it red
- [x] T006 (gate 32; g34d) [US1] Separate opening from creating, ask the question beside the window's thread before the question about unsaved changes and again under the lock, in `src/gui/document.cpp` and `src/gui/document.h` (FR-001, FR-006)
- [x] T007 (gate 32; g34d) [US1] Let the start screen, `--workspace` and a stored AI song use the opening way in `src/gui/mainwindow.cpp`, `src/gui/mainwindow.h`, `src/gui/main.cpp` and `src/gui/ai_new_song_window.cpp` (FR-001)

## Phase 4: User Story 2 - An empty or half-made song file is left alone (P1)

**Goal**: such a file is refused, a finished song never. **Independent test**: `ctest -R "mg4856.ac0[36]"`

- [ ] T008 [US2] Tests `unfinishedFileRefused` (five kinds of files) and `songAfterCrashOpens` in `tests/gui/test_mg4856_opening_is_safe.cpp`. Plants p3 and p4 turn them red (FR-005)
- [x] T009 (gate 32; g34d) [US2] Change the test of an empty file to the refusal, and name ruling 298, in `tests/gui/test_mg4049_damaged_song_guard.cpp`; `specs/4049-*` stays as it is

## Phase 5: User Story 4 - New Song still makes a song (P1)

**Goal**: the creating way works as before. **Independent test**: `ctest -R "mg4856.ac04"`

- [x] T010 (gate 32; plant p5 red; g34d) [US4] Test `newSongStillCreates` in `tests/gui/test_mg4856_opening_is_safe.cpp`. Plant p5 turns it red (FR-004)
- [ ] T017 [US2] Test `bigUnfinishedFileIsNotFilled` in `tests/gui/test_mg4856_opening_is_safe.cpp`: a half-made file above 8 MB is not filled with a song (FR-001's exception). Plant p1 turns it red when the open may create
- [x] T018 (gate 32; g34d) [US4] The newer tests that open a new folder make their song first, with `tests/support/new_song_folder.h`
- [x] T011 (gate 32; g34d) [US4] Let older tests that want a new song use the creating way in `tests/gui/test_mg4350_recovery_every_door.cpp`, `tests/gui/test_start_screen.cpp` and `tests/gui/test_enter_key.cpp`

## Phase 6: User Story 3 - Commands and the tool server keep the same rule (P2)

**Goal**: no program makes a song when it should open one. **Independent test**: `ctest -R cli.mg4856`

- [ ] T012 [US3] Test of four programs on three folders in `tests/cli/mg4856_opening_is_safe.cmake`. Plants p2 and p3 turn it red
- [x] T013 (gate 32; g34d) [US3] Ask the question before every writing open that is not `create` or an import in `src/cli_ws/ws_cli.cpp`, `src/cli_ws/studio_host.cpp` and `src/cli_ws/mcp_main.cpp` (FR-001, FR-004)

## Phase 7: Polish

- [x] T014 (text; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Say that opening never makes a song in `docs/guides/quickstart.md` (FR-007)
- [x] T015 (gate 32; g34d) Build the targets of `quickstart.md` and run its test selection green
- [ ] T016 Run the six plants of `quickstart.md` and record the red tests of each (SC-003)

## Dependencies

T002 before T003; T003 before every story. US2 and US4 need T006. US3 needs only T003. T015 before T016.
Parallel: US3 with US1; T014 at any time.

## Implementation strategy

US1, US2 and US4 join together: a refusal without the creating way would stop New Song. US3 can follow, but is part of the same change.
