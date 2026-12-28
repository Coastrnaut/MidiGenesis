# Tasks: Closing asks about a recorded take that was neither kept nor discarded

**Input**: Design documents from `specs/4461-mg-4461-closing-asks-about-a-recorded-take/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/question.md

**Tests**: asked for; they record with the mock MIDI input and close the real window. Planted faults: the table in quickstart.md.

## Phase 1: Setup

- [ ] T001 Show the fault: slot waitingTakeIsAskedAbout in tests/gui/test_close_asks_about_a_take.cpp is red on today's code. If it is green, stop and report

## Phase 2: User Story 1 - The take isn't lost by closing (P1)

**Goal**: no take goes without a question. **Independent test**: slots waitingTakeIsAskedAbout, goBackKeepsTheTake, keepPutsTheNotesInTheSong.

- [ ] T002 [US1] Slots goBackKeepsTheTake, keepPutsTheNotesInTheSong, refusedKeepStaysOpen, runningRecordingIsStoppedAndAskedAbout, emptyRecordingAsksNothing,
  noTakeNoQuestion, keptTakeStaysAfterCancel, saveFailsAfterKeep in tests/gui/test_close_asks_about_a_take.cpp; answerIsAskedAboutBeforeATake in tests/gui/test_verb_reply_kept.cpp
- [ ] T003 [US1] `mayLoseRecordedTake()` in src/gui/mainwindow.h and src/gui/mainwindow.cpp with the words of contracts/question.md; `closeEvent` calls it after the
  questions about AI answers (FR-001 to FR-006)

## Phase 3: Guide and proof

- [ ] T004 [P] docs/guides/professional.md, beside "Transport > MIDI devices...": a recording is kept or discarded, and closing asks (FR-007)
- [ ] T005 Register backlog.mg_4461.ac01 to ac04 (SC-001 to SC-004) in tests/qt/CMakeLists.txt
- [ ] T006 Apply each planted fault of quickstart.md in turn; exactly the named slot is red
- [ ] T007 Targeted run: the line in quickstart.md

## Dependencies

T001, T002, T003 in this order; T005 to T007 last. **Parallel**: only T004.

## Implementation strategy

One small change. Built by the agent that has `closeEvent` in hand (MG-4441), before or after it, never at the same time in two places.
