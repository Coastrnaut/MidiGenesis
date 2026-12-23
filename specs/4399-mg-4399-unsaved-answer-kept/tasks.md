# Tasks: An unsaved AI answer is tried again at every save and never lost without a question (MG-4399)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/unsaved-answer.md, quickstart.md
**Rule**: a task is ticked only from a log; the log is named beside the tick. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

## Phase 1: Setup

- [ ] T001 Register the cases of tests/gui/test_unsaved_answer_kept.cpp as `backlog.mg4399.*` in tests/qt/CMakeLists.txt

## Phase 2: Foundation

- [ ] T002 Write the window, the stand-in model and the song file lock for the tests in tests/gui/test_unsaved_answer_kept.cpp
- [ ] T003 Add `unsavedAnswers()` and `saveUnsavedAnswers()` in src/gui/composer_session.h and src/gui/composer_session.cpp

## Phase 3: User Story 1 - The next save of the song also saves the answer (P1)

**Independent test**: savedWithTheSong, savedAfterAnEdit

- [ ] T004 [US1] Write savedWithTheSong and savedAfterAnEdit in tests/gui/test_unsaved_answer_kept.cpp and run them red
- [ ] T005 [US1] Store on the older version in `persist()`, and keep that version after an approval, in src/gui/composer_session.cpp
- [ ] T006 [US1] Try again after a save of the song in src/gui/composer_session.cpp
- [ ] T007 [US1] Correct the status when the answer brought no change (FR-008), with the case nothingToList, in
  src/gui/composer_session.cpp and tests/gui/test_unsaved_answer_kept.cpp

## Phase 4: User Story 2 - Closing asks before the answer is lost (P1)

**Independent test**: closingAsks, closingSavesFirst

- [ ] T008 [US2] Write closingAsks (with the status before and after a failed try), closingSavesFirst and
  closingAsksWithoutAPlaceToSave in tests/gui/test_unsaved_answer_kept.cpp and run them red
- [ ] T009 [US2] Add `mayLoseSessionAnswer()` and its call in `closeEvent` in src/gui/mainwindow.h and src/gui/mainwindow.cpp

- [ ] T016 [US2] Store each answer as it arrives with tools on too, and count what isn't stored, in src/gui/composer_session.cpp,
  src/gui/composer_session.h and src/orchestration/coordinator.cpp; FR-007 of specs/4103-mg-4103-composer-run-keeps-each-proposal/spec.md
- [ ] T017 [US2] Ask about a paid request under way and close when the run has ended: `mayStopSessionRequest()` in
  src/gui/mainwindow.h and src/gui/mainwindow.cpp
- [ ] T018 [US2] Write closingDuringARun, closingDuringAPaidRequest and the row "tools on" of closingAsks in
  tests/gui/test_unsaved_answer_kept.cpp; register them in tests/qt/CMakeLists.txt
- [ ] T019 [US2] List what had arrived when a run is cancelled or goes offline: `finishCancelled()` in src/orchestration/coordinator.cpp;
  tests closingDuringAPaidRequest (row "an answer arrived") and stoppingKeepsWhatArrived (reader HH, 2026-12-23)
- [ ] T020 [US2] A decided plan isn't counted while the run goes on: `runAsync()` in src/gui/composer_session.cpp; test
  decidedPlanIsNotUnsaved
- [ ] T021 [US2] A session started without a song folder is never written into one opened later, and refuses no start there:
  `persist()`, `persistsHere()` and `mayReplaceSession()` in src/gui/composer_session.cpp; test otherSongKeepsItsOwn

## Phase 5: User Story 3 - A new session doesn't replace the answer (P2)

**Independent test**: startKeepsTheAnswer

- [ ] T010 [US3] Write startKeepsTheAnswer in tests/gui/test_unsaved_answer_kept.cpp and run it red
- [ ] T011 [US3] Refuse the start in src/gui/composer_session.cpp

## Phase 6: Finish

- [ ] T012 [P] Say it in docs/guides/ai-composer.md
- [ ] T013 Run all `backlog.mg4399` cases green on a build with nothing left to do
- [ ] T014 Make each planted fault of quickstart.md fail its case, and put the code back
- [ ] T015 Run the neighbours (mg4103, composer session, close and save tests) and the list, guide and rule tests

## Dependencies

T001, T002 -> T004, T008, T010 -> T003 -> T005 to T007, T009, T011 -> T013 -> T014 -> T015. T012 at any time. T016 to T020 (readers FF and HH, 2026-12-23) before T013. The stories share T003; the
rest of each can be built and tested alone.

## Parallel example

T012 beside any other task (another file).

## Strategy

US1 first: it makes the message on the screen true. US2 protects what US1 couldn't save. US3 closes the last way to lose it.
