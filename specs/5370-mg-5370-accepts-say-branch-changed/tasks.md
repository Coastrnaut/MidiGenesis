# Tasks: Accept the candidate and Accept part say when the branch changed

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [contracts/accept-changed-branch.md](contracts/accept-changed-branch.md)

A task box is ticked only from a build or test log (TICK-RULE). Tests are committed before the code.

## Phase 1: Setup

- [ ] T001 Register the slots of tests/gui/test_mg5370_accepts_changed_branch.cpp as backlog.mg_5370.* in tests/qt/CMakeLists.txt

## Phase 2: Shared base

- [ ] T002 `askAccept`, the question box that survives the end of its window, for both ways in src/gui/compare_dock.h and src/gui/compare_dock.cpp

## Phase 3: User Story 1, Accept the candidate (P1)

Independent test: slots acceptNamesTheChange, acceptNoKeepsTheBranch.

- [ ] T003 [US1] Tests in tests/gui/test_mg5370_accepts_changed_branch.cpp, in the real window with the real question box
- [ ] T004 [US1] The places above today's question and the text after a No in src/gui/compare_dock.cpp
- [ ] T005 [US1] The row of the box names its test in tests/gui/test_safe_questions.cpp

## Phase 4: User Story 2, Accept part (P1)

Independent test: slots partNamesTheChange, partNoKeepsTheBranch.

- [ ] T006 [US2] Tests in tests/gui/test_mg5370_accepts_changed_branch.cpp
- [ ] T007 [US2] The question for a changed branch and the text after a No in src/gui/candidate_decisions_panel.cpp

## Phase 5: User Story 3, a change while the person decides (P2)

Independent test: slots acceptAsksAgain, partAsksAgain, partAfterPreview, partPreviewMadeAgain.

- [ ] T008 [US3] Tests in tests/gui/test_mg5370_accepts_changed_branch.cpp
- [ ] T009 [US3] Ask about the newer change in src/gui/compare_dock.cpp; preview again (FR-004) and ask in src/gui/candidate_decisions_panel.h and src/gui/candidate_decisions_panel.cpp

## Phase 6: User Story 4, nothing changed (P2)

Independent test: slots acceptAsksNothingMore, partAsksNothingMore, ownEditIsNeverNamed.

- [ ] T010 [US4] Tests in tests/gui/test_mg5370_accepts_changed_branch.cpp

## Phase 7: Finish

- [ ] T011 [P] One sentence at Promote a candidate in docs/guides/professional.md
- [ ] T012 Red log at the test commit, green log with the code, for the lines of quickstart.md
- [ ] T013 Rows for the new tests in tests/test-audit.tsv, written by the build that joins the branch
- [ ] T014 The owner's yes to the new words (list for the owner, from W29) before the push

## Dependencies

T001, T003, T006, T008, T010 (one commit) before T002; that before T004, T007, T009. T005 with T004. T011 to T014 last. The first story alone is already useful.

## Phase 8: Convergence

- [ ] T015 Test in tests/gui/test_mg5370_accepts_changed_branch.cpp: the decisions window is closed, or another branch is opened, while the question of Accept part is open; nothing is stored per Edge Cases (partial)
- [ ] T016 Say in spec.md which stated behaviour of MG-508 and MG-1382 this feature replaces (refused as stale) and which older test follows it (tests/gui/test_ab_audition.cpp, acceptKeepsLocksAndNewerEdits) per FR-003, FR-004 (partial)
- [ ] T017 A new preview with the same result goes on only when it is safe: test partTakenDuringTheQuestion in tests/gui/test_mg5370_accepts_changed_branch.cpp first, then `previewAgain` in
  src/gui/candidate_decisions_panel.cpp per FR-004 (closeout/reads-5370.md, M1)
