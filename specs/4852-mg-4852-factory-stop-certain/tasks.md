# Tasks: Stop, Pause and Resume in the factory windows are certain

**Input**: Design documents from `specs/4852-mg-4852-factory-stop-certain/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stop-pause.md

**Tests**: asked for by the builder rules: one test and one plant per acceptance point. A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Create `tests/gui/test_mg4852_stop_is_certain.cpp` with a blocking mock route (songs started are counted; a song ends only when the test lets it)

## Phase 2: Foundational

- [ ] T002 Add `RunControl` and `RunOptions::control` in `include/midigenesis/ai/factory.h`
- [ ] T003 Make `setFlag` report a failed write or removal with the full path in `src/ai/factory/factory_run.cpp` (FR-005)
- [ ] T004 Add `src/gui/factory_run_hold.h` and `src/gui/factory_run_hold.cpp`: ask (memory first, then the mark), clear, the sentence (FR-001, FR-003, FR-011)

## Phase 3: User Story 1 - Stop and Pause hold, whatever the disk does (P1)

**Goal**: no further song after Stop or Pause. **Independent test**: a blocked mark, one round of songs in flight, count the starts.

- [ ] T005 [US1] Look at the two marks and the two requests at the start of the gate, again directly before the attempt, and in the wait for a usage reset, in `src/ai/factory/factory_run.cpp` (FR-002, FR-007, FR-012)
- [ ] T006 [US1] Stop and Pause with their words in `src/gui/factory_ask_view.h` and `src/gui/factory_ask_view.cpp` (FR-001, FR-003, FR-004)
- [ ] T007 [US1] The same on the Run page, for the folder of the running batch, in `src/gui/factory_run_page.h` and `src/gui/factory_run_page.cpp` (FR-008)
- [ ] T008 [US1] Test slots stopHoldsWithoutTheMark, pauseHoldsWithoutTheMark, askedIsSaidAtOnce, stopDuringTheUsageReading, stopWhileNothingRuns, unexaminableMarkHolds in `tests/gui/test_mg4852_stop_is_certain.cpp`

## Phase 4: User Story 2 - Resume never pretends (P2)

**Goal**: Resume goes on or names the mark that stays. **Independent test**: a PAUSE mark that can't be removed.

- [ ] T009 [US2] Resume and the running state in `src/gui/factory_ask_view.cpp`, Continue in `src/gui/factory_run_page.cpp` (FR-005, FR-009, FR-011)
- [ ] T010 [US2] Test slots resumeNamesTheMarkThatStays, pauseHoldsWithoutTheMark (Resume, then Pause again), continueNamesTheMarkThatStays, resumeCommandNamesTheMark in `tests/gui/test_mg4852_stop_is_certain.cpp`, with one attempt per song and unchanged plan and consent bytes after a Resume (FR-010)

## Phase 5: User Story 3 - Closing a factory window stops its run (P2)

**Goal**: the end of a window starts no further song. **Independent test**: destroy each window with a blocked mark.

- [ ] T011 [US3] Both destructors ask through the helper before they wait, in `src/gui/factory_ask_view.cpp` and `src/gui/factory_run_page.cpp` (FR-006)
- [ ] T012 [US3] Test slots endOfTheBatchWindowStops, endOfTheRunPageStops, runPageStopsItsOwnRun in `tests/gui/test_mg4852_stop_is_certain.cpp`

## Phase 6: Repairs after the review J4852

- [ ] T016 One request per run folder for the life of the studio, known by the tidied path, in `src/gui/factory_run_hold.h` and `src/gui/factory_run_hold.cpp` (FR-011)
- [ ] T017 Resume ends a Stop, Stop wins over an ended round with its code, and the words come before the file, in `src/gui/factory_ask_view.cpp` and `src/gui/factory_run_page.cpp` (FR-003, FR-005, FR-011, FR-012)
- [ ] T018 The full path when the run folder is gone, and unexaminable marks in the wait for a reset, in `src/ai/factory/factory_run.cpp` (FR-003, FR-007)
- [ ] T019 Test slots stopWhileNothingRuns (changed), stopAfterPause, folderThatIsGoneIsNamed, stopSurvivesAnotherFolder, rerunAfterStopIsHeld, continueDuringARunIsTrue and killedAfterStop in `tests/gui/test_mg4852_stop_is_certain.cpp`
- [ ] T021 Look at Stop once more right before Claude Code starts, in `include/midigenesis/ai/factory.h`, `src/ai/factory/factory_run.cpp` and `src/qt/factory_cli_route.cpp`; test in `tests/cli/factory/test_factory_cli_route.cpp` (FR-002, FR-013)
- [ ] T022 The batch window says how many songs the last look held and how one is made, in `src/gui/factory_ask_view.cpp`, `src/gui/factory_run_page.cpp` and `src/ai/factory/factory_run.cpp`; slot lastMomentStopNamesTheRunPage in `tests/gui/test_mg4850_close_batch.cpp` (FR-013; needs T002 of MG-4850)
- [ ] T020 Stop, Pause and closing in `docs/guides/privacy-security.md` (Batches), on a commit of its own that waits for the owner's yes

## Phase 7: Polish

- [ ] T013 Plants outside the repository, each turning its named slot red; the log is kept outside the repository
- [ ] T014 Regression run of quickstart.md
- [ ] T015 The words of contracts/stop-pause.md in the list for the owner

## Dependencies

T001 to T004 first; then US1, US2 and US3 in this order (the same two window files); T013 to T015 last.

## Parallel opportunities

None inside one agent: the windows share files. T001 can be written beside T002 to T004.

## Implementation strategy

MVP: User Story 1. User Stories 2 and 3 follow in the same build.
