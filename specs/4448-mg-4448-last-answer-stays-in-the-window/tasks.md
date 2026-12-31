# Tasks: An answer of an AI action that can't be stored stays in the window

**Input**: Design documents from `specs/4448-mg-4448-last-answer-stays-in-the-window/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/window.md; MG-4443 merged first

**Tests**: asked for; stand-in model only. Planted faults: the table in quickstart.md.

## Phase 1: Setup

- [ ] T001 Show the fault: slot onlyAnswerStaysAndIsStoredLater in tests/gui/test_unstored_action_answer.cpp is red on today's code. If it is green, stop and report
- [x] T002 (`closeout/boxes-gate12.md` at 6ce317f03b; core.mg4448_unstored_answer green in gate 11, MG-1807 run 20261228T052659Z) Check research.md R2 in tests/core_standalone/mg4448_unstored_answer_check.cpp: a candidate added to a task that waits for approval is listed in Approvals. If not, list it
  through its own task in every case and say so in plan.md

## Phase 2: User Story 1 - The answer is still there (P1)

**Goal**: an answer that can't be stored can be stored later. **Independent test**: slot onlyAnswerStaysAndIsStoredLater.

- [x] T003 (`closeout/boxes-gate12.md` at 6ce317f03b; core.mg4448_unstored_answer green in gate 11, MG-1807 run 20261228T052659Z) [US1] Core cases lateAnswerOnItsVersion, lateAfterTheOthersWereDecided, secondFailureStoresNoneTwice, refused answer, several answers in
  tests/core_standalone/mg4448_unstored_answer_check.cpp; registered as core.mg4448_unstored_answer in tests/ai_actions.cmake
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; core.mg4448_unstored_answer green in gate 11, MG-1807 run 20261228T052659Z) [US1] `UnstoredAnswer`, `storeUnstored`, `discardUnstored` and the filling of `UnfinishedAction` in include/midigenesis/orchestration/contextual_actions.h and
  src/orchestration/contextual_actions.cpp (FR-001, FR-003, FR-006)
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; all nine slots through backlog.mg_4448.ac01, ac02 and ac04, green in gate 11, MG-1807 run 20261228T052659Z) [US1] Slots refusedAnswerStaysToo, thirdOfThreeStaysAndJoins, noNewRequestMeanwhile, noOtherFile, keyLikeTextIsNotWritten, anotherSongMeanwhile, cutReplyShowsItsOwnText, replyWithoutTextSaysSo, refusedAnswerEndNotRecorded in tests/gui/test_unstored_action_answer.cpp
- [x] T006 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4448.ac01 and ac04 green in gate 11, MG-1807 run 20261228T052659Z) [US1] The box with text, Store and Copy, and the buttons that are off meanwhile, in src/gui/context_action_dialog.h and src/gui/context_action_dialog.cpp, words of
  contracts/window.md (FR-002, FR-004, FR-007)

## Phase 3: User Story 2 - Closing asks (P1)

**Goal**: only the person's press drops the answer. **Independent test**: slots closingTheWindowAsks, closingTheStudioAsks.

- [x] T007 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4448.ac03 green in gate 11, MG-1807 run 20261228T052659Z) [US2] The slots closingTheWindowAsks, closingTheWindowStoresFirst, closingTheStudioAsks and endOfTheWindowsSession in tests/gui/test_unstored_action_answer.cpp
- [x] T008 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4448.ac03 green in gate 11, MG-1807 run 20261228T052659Z) [US2] `mayLoseAnswer()` in src/gui/context_action_dialog.cpp for every way the window closes, its call for each open window in `closeEvent`, and one try without a question when Windows ends its session, src/gui/mainwindow.cpp (FR-005)

## Phase 4: Guide and proof

- [x] T009 (`closeout/boxes-gate12.md` at 6ce317f03b: the paragraph read; docs.guide_ai_composer green in gate 11, MG-1807 run 20261228T052659Z) [P] docs/guides/ai-composer.md, after "Several alternatives, and the song can't be saved any more.": what the window keeps, and what closing asks (FR-008)
- [x] T013 (`closeout/boxes-gate12.md` at 6ce317f03b: the amendment read) specs/4400-mg-4400-earlier-answers-listed/amendments/001.md: its FR-006 and the edge case "the first answer already can't be stored" now follow MG-4448 (the window no longer says "Not created")
- [x] T010 (`closeout/boxes-gate12.md` at 6ce317f03b; tests/qt/CMakeLists.txt:2425-2426, ac01 to ac04 green in gate 11, MG-1807 run 20261228T052659Z) Register backlog.mg_4448.ac01 to ac04 (SC-001 to SC-004) in tests/qt/CMakeLists.txt
- [ ] T011 Apply each planted fault of quickstart.md in turn; exactly the named test is red
- [x] T012 (`closeout/boxes-gate12.md` at 6ce317f03b; every test of the quickstart line green in gate 11, MG-1807 run 20261228T052659Z) Targeted run: the line in quickstart.md

## Dependencies

T001, T002 first; T013 with T009; T003 before T004; T005 before T006; US2 after US1; T010 to T012 last. **Parallel**: only T009.

## Implementation strategy

US1 alone already saves the answer while the window is open; US2 belongs in the same merge.
