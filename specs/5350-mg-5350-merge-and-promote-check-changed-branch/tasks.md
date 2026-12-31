# Tasks: Merge from branch and Promote candidate say when the branch changed

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [contracts/changed-branch.md](contracts/changed-branch.md)

A task box is ticked only from a build or test log (TICK-RULE). Tests are committed before the code.

## Phase 1: Setup

- [ ] T001 Register the slots of tests/gui/test_mg5350_changed_branch.cpp as backlog.mg_5350.* in tests/qt/CMakeLists.txt

## Phase 2: Shared base

- [ ] T002 Changed places since the version seen, the first 12 and the sentence in src/gui/changed_branch.h and src/gui/changed_branch.cpp; the list of src/gui/session_controls_bar.cpp uses it
- [ ] T003 `activeBranchIsAt` in src/gui/document.h and src/gui/document.cpp

## Phase 3: User Story 1, Merge from branch (P1)

Independent test: slots mergeNamesTheChange, mergeNoKeepsTheBranch.

- [ ] T004 [US1] Tests in tests/gui/test_mg5350_changed_branch.cpp, with the real question box and the menu command
- [ ] T005 [US1] The question before the store and the text after a No in src/gui/merge_dialog.cpp
- [ ] T006 [US1] A row for the new box in tests/gui/test_safe_questions.cpp

## Phase 4: User Story 2, Promote candidate (P1)

Independent test: slots candidateNamesTheChange, candidateNoKeepsTheBranch.

- [ ] T007 [US2] Tests in tests/gui/test_mg5350_changed_branch.cpp
- [ ] T008 [US2] The places in the question and the text after a No in src/gui/mainwindow.cpp

## Phase 5: User Story 3, a change while the person decides (P2)

Independent test: slots mergeAsksAgain, mergeAfterPrepare, mergeShowsNewRows, candidateAsksAgain.

- [ ] T009 [US3] Tests in tests/gui/test_mg5350_changed_branch.cpp
- [ ] T010 [US3] Prepare again, keep choices of unchanged rows, ask about the newer change in src/gui/merge_dialog.cpp and src/gui/mainwindow.cpp

## Phase 6: User Story 4, nothing changed (P2)

Independent test: slots mergeAsksNothing, candidateAsksNothing (green before the code too; they guard against needless questions).

- [ ] T011 [US4] Tests in tests/gui/test_mg5350_changed_branch.cpp

## Phase 7: Finish

- [x] T012 [P] (a text; independent reader: done as written, C:/GIT/MidiGenesis-tmp/closeout/reads-5350.md, sha256 ac490c88d6, read at 74ab9a70fe; the sentence added since is MG-5370's; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) One sentence at each command in docs/guides/professional.md
- [ ] T013 Red log at the test commit, green log with the code, for the lines of quickstart.md
- [ ] T014 Rows for the new tests in tests/test-audit.tsv, written by the build that joins the branch
- [ ] T015 The owner's yes to the new words (W25 to W28) before the push

## Dependencies

T001, T004, T007, T009, T011 before T002, T003; those before T005, T008, T010. T006 with T005. T012 to T015 last. The first story alone is already useful.

## Phase 8: Convergence

- [ ] T016 Tests with an edit of the person that isn't stored yet, alone and with another writer's version, for both commands in tests/gui/test_mg5350_changed_branch.cpp per FR-006 (partial)

## Phase 9: The reader's points (closeout/reads-5350.md, M1 and S1)

- [ ] T017 [US3] Slot mergeShowsNewValues in tests/gui/test_mg5350_changed_branch.cpp, then the comparison of the source's version in `prepareAgain` in src/gui/merge_dialog.cpp per FR-004
- [ ] T018 [US3] Slot mergeNamesAFollowedChange in the same file, then the version seen at Prepare in src/gui/merge_dialog.cpp per User Story 3, scenario 2
