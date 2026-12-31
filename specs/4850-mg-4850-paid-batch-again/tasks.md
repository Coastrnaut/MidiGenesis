# Tasks: A paid batch can be taken up again

**Input**: Design documents from `specs/4850-mg-4850-paid-batch-again/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/batch-window.md; MG-4852 on the same branch

**Tests**: asked for by the builder rules: one test and one plant per acceptance point. A task is ticked only from a build or test log.

## Phase 1: Setup

Moved to MG-5424 on 2026-12-31 (amendments/001.md): T001.

## Phase 2: Foundational

Moved to MG-5424 on 2026-12-31 (amendments/001.md): T003. T002 stays.

- [ ] T002 (built with US4, because MG-4852 names the Run page; its fields in `src/gui/factory_run_page.cpp`) Write `arm.json` in `planAsk`, after a check that it gives the plan's label, in `src/orchestration/factory_ask_plan.cpp` (FR-001)

## Phase 3: User Story 1 - Go on with an earlier batch (P1)

**Goal**: the unsent songs of an earlier batch can be sent. **Independent test**: a finished pilot, a new window on its folder, Release.

Moved to MG-5424 on 2026-12-31 (amendments/001.md): T004 to T008.

## Phase 4: User Story 2 - Approve again (P1)

**Goal**: an old approval is renewed in the window. **Independent test**: an approval of 25 hours ago.

Moved to MG-5424 on 2026-12-31 (amendments/001.md): T009 to T011.

## Phase 5: User Story 4 - A running batch is never hidden (P1)

**Goal**: window or "Show the batch" is always visible. **Independent test**: Close with songs under way, show, Stop.

- [ ] T012 [US4] The question of Close, X and Esc in `src/gui/factory_ask_view.h` and `src/gui/factory_ask_view.cpp`; "Show the batch" and "Stop the batch" in `src/gui/factory_batch_strip.h` and `src/gui/factory_batch_strip.cpp`; the kept window in `src/gui/studio_shell.h` and `src/gui/studio_shell.cpp` (FR-008)
- [ ] T013 [US4] The question on closing the studio in `src/gui/mainwindow.h` and `src/gui/mainwindow.cpp` (FR-009)
- [ ] T014 [US4] Test slots closeAsksAndStops, escAndEnterChangeNothing, keepGoingStaysInSight and studioCloseAsks in `tests/gui/test_mg4850_close_batch.cpp`, through the real windows
- [ ] T020 [US4] The numbers and the question in `src/gui/factory_batch_close.h` and `src/gui/factory_batch_close.cpp`, with the unknown number (FR-008, FR-013)
- [ ] T021 [US4] The Run page's question, numbers and status bar buttons in `src/gui/factory_run_page.h`, `src/gui/factory_run_page.cpp`, `src/gui/studio_shell.cpp` and `src/gui/mainwindow.cpp` (FR-014); its old question out of `tests/cli/studio/audit/coverage-map.json` and `tests/cli/studio/parity/parity-map.json`
- [ ] T022 [US4] The session end as a Pause (FR-015), the question about a waiting batch and the order of the questions (FR-016) in `src/gui/mainwindow.cpp`, and the way back on a new request in `src/gui/studio_shell.cpp` (FR-008)
- [ ] T023 [US4] Test slots stopThatCannotBeWritten, endOfTheProgramStops, unreadableRecordsAreSaid, sessionEndPausesWithoutAsking, pausedBatchIsNotSaidToGoOn, waitingBatchIsNotLost, batchQuestionComesLast, killedWhileHidden, newRequestShowsTheHiddenBatch, runPageStaysInSight and runPageWindowAsks in `tests/gui/test_mg4850_close_batch.cpp`
- [ ] T024 [US4] The next start of the studio names a batch that the end of the session paused or that waited then: `src/gui/factory_batch_notice.h`, `src/gui/factory_batch_notice.cpp`, `src/gui/mainwindow.cpp`, `src/gui/studio_shell.cpp`; slots nextStartNamesThePausedBatch and nextStartNamesTheRunPageBatch (FR-018)
- [ ] T025 [US4] A batch waits for the person by its songs never tried and by Stop, with Resume and Stop after a refused start or an early end, all batches held in memory first at the session end, and no word about a done batch: `src/gui/factory_ask_view.h`, `src/gui/factory_ask_view.cpp`, `src/gui/factory_batch_close.h`, `src/gui/factory_batch_close.cpp`, `src/gui/factory_batch_strip.h`, `src/gui/factory_batch_strip.cpp`, `src/gui/factory_run_hold.h`, `src/gui/mainwindow.cpp`; slots loginEndIsNotLost, refusedReleaseIsNotLost and sessionEndHoldsAllFirst (FR-005, FR-008, FR-015, FR-016)
- [ ] T026 [US4] After a called-off log-off the windows say who paused the batch and closing asks again; Continue ends the waiting to close; Stop can be tried again and closing names the reason: `src/gui/factory_run_hold.h`, `src/gui/factory_run_hold.cpp`, `src/gui/factory_ask_view.cpp`, `src/gui/factory_run_page.cpp`, `src/gui/factory_batch_strip.cpp`, `src/gui/mainwindow.cpp`; slots calledOffSessionEndAsksAgain, continueKeepsTheStudioOpen, stopCanBeTriedAgain and folderWithoutArmFileIsAsBefore (FR-009, FR-015)
- [ ] T027 [US4] The questions and the box at the next start count songs never tried and songs without a result apart, name Resume before Release, say when the batch is made elsewhere, and a batch that is given up leaves no words: `src/gui/factory_batch_close.h`, `src/gui/factory_batch_close.cpp`, `src/gui/factory_batch_notice.cpp`, `src/gui/factory_batch_strip.cpp`, `src/gui/studio_shell.cpp`; slots loginEndIsNotLost, startBoxCountsSongsWithoutResult, pilotThatEndedNamesResumeFirst, stoppedBatchGivesWayQuietly and batchMadeElsewhereIsSaid (FR-008, FR-016, FR-018)

## Phase 6: User Story 3 - Make one song again (P2)

**Goal**: one new attempt of one song. **Independent test**: an uncertain song, No, then Yes.

Moved to MG-5424 on 2026-12-31 (amendments/001.md): T015 and T016.

## Phase 7: Polish

T017 to T019 are for User Story 4 here; MG-5424 has its own.

- [ ] T017 One plant per acceptance point (outside the repository); each turns its slot red
- [ ] T018 Regression: the expression of quickstart.md, `test_levels`, `test_keyboard_action_map`, `test_menu_letters_free`, `test_palette_catalogue`, `core.shell_levels`
- [ ] T019 The generated views of the catalogue (inventory, panel reference, catalogue page, action audit) in a separate last commit

## Dependencies

T001-T003 first. MG-4833 must have joined before US1 (FR-017). US1 before US2 and US3 (they need an opened batch); US4 needs none of them, needs MG-4852, and joins together with it from one branch. T011 last of the code.

## Parallel example

T006 and T013 touch different files and can be written side by side.

## Implementation strategy

US1 with US2 is the smallest useful part: after it no paid pilot is lost. US4 is built first, together with MG-4852; US3 follows.
