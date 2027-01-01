# Tasks: Closing answers within a few seconds while another program holds the song

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/close-wait.md

Boxes are ticked only from an independent reader's report or a build and test log.

## Phase 1: Setup

- [ ] T001 Register the new core check in `tests/workspace_saving.cmake`; `tests/gui/test_mg5402_close_held_song.cpp` is found by the glob, and `tests/qt/CMakeLists.txt` gives it Qt Sql for the second connection

## Phase 2: Foundational

- [ ] T002 `WriteWait` and `withWriteWait` in `include/midigenesis/workspace/write_wait.h` (spent is never less than 0; the clock can be handed in)
- [ ] T003 `shareWriteWait` and `SharedWriteWait` in `include/midigenesis/workspace/store.h`; `src/workspace/store.cpp` waits as told; `include/midigenesis/workspace/health.h` hands it on
- [ ] T004 `src/workspace_qt/sqlite_store.cpp`: the waiting time is set for `BEGIN IMMEDIATE` only and set back directly after it; `watchWritesForTest`

## Phase 3: User Story 1 - The first question comes soon (P1)

**Independent test**: `firstQuestionComesSoon`, `editOnItsWayCounts`

- [ ] T005 [P] [US1] Core check in `tests/core_standalone/mg5402_close_wait_check.cpp`: a held store, an edit and three sessions with running steps: four tries, 5000 ms and then 250 ms for each later write
- [ ] T006 [P] [US1] Window check in `tests/gui/test_mg5402_close_held_song.cpp`: an unsaved answer and three sessions; sums per question
- [ ] T007 [US1] `src/gui/document.cpp`: `shutdown` with a shared wait; the wait for a save on its way counts
- [ ] T008 [US1] `src/gui/mainwindow.cpp`: one `WriteWait` per close, given to each writing step, renewed after each question and before Retry save
- [ ] T009 [US1] `src/gui/context_action_dialog.cpp`: the store and the discard of an unsaved answer use it at closing

## Phase 4: User Story 2 - Nothing is lost that is saved today (P1)

**Independent test**: `shortHoldSavesAll`, `freeBetweenWrites`, the core check's cases with a release

- [ ] T010 [P] [US2] Core cases: a hold of 2 s saves everything; free between two writes; a new try after `renew()`
- [ ] T011 [P] [US2] Window cases: a hold of 2 s closes without a question; free between two writes; Retry save has its own 5 s
- [ ] T012 [US2] `src/orchestration/session_service.cpp`: a session with nothing to move is read, not written; core case

## Phase 5: User Story 3 - The question itself answers (P2)

**Independent test**: `automaticSavesTryBriefly`, `arrivingAnswerKeepsItsWait`

- [ ] T013 [P] [US3] Window cases: an automatic save while the question is open, and after "Go back"; an answer that arrives while a question is open
- [ ] T014 [US3] `src/gui/document.cpp` and `src/gui/studio_shell.cpp`: `heldWhileClosing`; an automatic save beside a question comes later instead of failing
- [ ] T017 [US3] Window case `automaticSaveComesLater`: no failed save is told, and the draft and the edit are stored once the song is free

- [ ] T018 [US3] `src/gui/document.cpp`: due edits aren't handed to the writer thread while the song is held (`putOffDueSave` in `pumpStore`); a save that was put off starts when the window stays (`setClosing`)
- [ ] T019 [US3] `src/gui/document.cpp` and `src/gui/mainwindow.cpp`: `keepWaitingEdits` when a question opens and when a save is put off; the file goes with the save (FR-010)
- [ ] T020 [US3] Window cases: `automaticSaveComesLater` with the background thread as in the product, `automaticSaveComesLaterOnTheWindowsThread`, `waitingEditIsKeptAtOnce`, `normalCloseLeavesNoFile`; `planted/background-save-not-put-off.patch` is written
- [ ] T021 [US3] Window cases: `keptEditIsOfferedAfterAnEnd` (a second studio is killed while the question is open), `putOffSaveRunsAtOnce` (SC-007), `discardedEditIsGone`, and `editIsTriedOnceMore` for FR-002; `planted/save-not-started-when-staying.patch` is written
- [ ] T022 [US3] `src/gui/mainwindow.cpp`: with the song held, edits that wait go into the file of the kept edits before the first write of a close waits (FR-010); window case `endInTheFirstWait` (a second studio is killed before any question)
- [ ] T023 [US2] `include/midigenesis/workspace/write_wait.h`: each later write has a short wait, all of them 1 s together at most (FR-002); core cases `shortWaitsEnd` and `shortForeignWrite`

## Phase 6: Polish

- [ ] T015 Build and tests of quickstart.md, with `backlog.mg4399.*`, `backlog.mg2900.*` and `core.workspace_shutdown_standalone` for unchanged words and results (FR-008); the reader checks in the diff that nothing new is sent or written (FR-009)
- [ ] T016 Red run on the older code as in quickstart.md, after the gate, by name

## Dependencies

T002 -> T003 -> T004 -> T007 -> T008, T009, T014, T017. The checks (T005, T006, T010, T011, T013) can be written beside them. User Story 1 alone is the smallest useful part; User Story 2 guards it and belongs to the same merge.
