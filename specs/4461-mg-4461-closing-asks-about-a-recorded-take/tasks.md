# Tasks: Closing asks about a recorded take that was neither kept nor discarded

**Input**: Design documents from `specs/4461-mg-4461-closing-asks-about-a-recorded-take/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/question.md

**Tests**: asked for; they record with the mock MIDI input and close the real window. Planted faults: the table in quickstart.md.

## Phase 1: Setup

- [x] T001 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader: MET, closeout/logs-a12b-g12/mg5279-mg4461-red.log, waitingTakeIsAskedAbout (song file) and (song folder) FAIL on the code before e9c95f11b6) Show the fault: slot waitingTakeIsAskedAbout in tests/gui/test_close_asks_about_a_take.cpp is red on today's code. If it is green, stop and report

## Phase 2: User Story 1 - The take isn't lost by closing (P1)

**Goal**: no take goes without a question. **Independent test**: slots waitingTakeIsAskedAbout, goBackKeepsTheTake, keepPutsTheNotesInTheSong.

- [x] T002 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader: MET, all nine slots in test_close_asks_about_a_take.cpp 133-286 plus answerIsAskedAboutBeforeATake in test_verb_reply_kept.cpp 941; both Passed in gate 14, MG-1807 run 20261228T230637Z) [US1] Slots goBackKeepsTheTake, keepPutsTheNotesInTheSong, refusedKeepStaysOpen, runningRecordingIsStoppedAndAskedAbout, emptyRecordingAsksNothing,
  noTakeNoQuestion, keptTakeStaysAfterCancel, saveFailsAfterKeep in tests/gui/test_close_asks_about_a_take.cpp; answerIsAskedAboutBeforeATake in tests/gui/test_verb_reply_kept.cpp
- [x] T003 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader: MET, mainwindow.h 645, mainwindow.cpp 4269-4295 and closeEvent 4350, after the questions about AI answers) [US1] `mayLoseRecordedTake()` in src/gui/mainwindow.h and src/gui/mainwindow.cpp with the words of contracts/question.md; `closeEvent` calls it after the
  questions about AI answers (FR-001 to FR-006)

## Phase 3: Guide and proof

- [x] T004 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader: MET by reading, docs/guides/professional.md 901-907) [P] docs/guides/professional.md, beside "Transport > MIDI devices...": a recording is kept or discarded, and closing asks (FR-007)
- [x] T005 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader: MET, tests/qt/CMakeLists.txt 2441-2449; backlog.mg_4461.ac01..ac04 Passed in gate 14, MG-1807 run 20261228T230637Z) Register backlog.mg_4461.ac01 to ac04 (SC-001 to SC-004) in tests/qt/CMakeLists.txt
- [ ] T006 Apply each planted fault of quickstart.md in turn; exactly the named slot is red
- [x] T007 (gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d: every test of quickstart.md's line Passed, test_close_asks_about_a_take, test_verb_reply_kept, test_midi_recording, test_studio_shutdown, test_save_keeps_the_song and backlog.mg_4461.*; `closeout/box-verdicts-g14.md`, fourth batch, MET) Targeted run: the line in quickstart.md

## Dependencies

T001, T002, T003 in this order; T005 to T007 last. **Parallel**: only T004.

## Implementation strategy

One small change. Built by the agent that has `closeEvent` in hand (MG-4441), before or after it, never at the same time in two places.
