# Tasks: A resumed run keeps the earlier changes

**Input**: Design documents from `specs/5022-mg-5022-resumed-run-keeps-earlier-changes/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for by the acceptance and SC-004

## Phase 1: Setup

- [ ] T001 Register `backlog.mg5022.earlier_changes_stay` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 The set of carried ids and the helpers `keepInRun` and `keptWaiting` in src/gui/composer_session.h and src/gui/composer_session.cpp

## Phase 3: User Story 1 - Cancel a resumed run and still decide everything (P1)

**Goal**: every earlier change stays listed and decidable after Cancel.

**Independent Test**: resumedRunKeepsEarlierChanges, rows "Cancel run" and "Cancel run, then the studio is opened again"

- [ ] T003 [US1] Test resumedRunKeepsEarlierChanges with its first two rows in tests/gui/test_run_controls_stop_sends.cpp, red on the code before this feature (SC-001, SC-002)
- [ ] T004 [US1] `start` fills the kept changes from the earlier run and marks them, in src/gui/composer_session.cpp (FR-001, FR-002)
- [ ] T005 [US1] `finishRefresh` counts them in the end text, and the running status leaves them out, in src/gui/composer_session.cpp (FR-007)
- [ ] T006 [US1] `approveRow` withdraws the undecided ones, and `waitingUnstored` doesn't count them, in src/gui/composer_session.cpp (FR-006, FR-008)

## Phase 4: User Story 2 - The program stops during a resumed run (P1)

**Goal**: the song's record names them at every moment of the run.

**Independent Test**: the third row of the test, and its look at the song between the first and the second role

- [ ] T007 [US2] The look at the song's record during the run, and the row "the studio closes during the resumed run", in tests/gui/test_run_controls_stop_sends.cpp (FR-001, FR-003)

## Phase 5: User Story 3 - A resumed run that finishes shows its own result (P2)

**Goal**: one row for each change, none from before.

**Independent Test**: the row "the resumed run finishes"

- [ ] T008 [US3] The row "the resumed run finishes" in tests/gui/test_run_controls_stop_sends.cpp (SC-003)
- [ ] T009 [US3] `keepAnswerNow` replaces in place and `finishRefresh` drops the rest after a completed run, in src/gui/composer_session.cpp (FR-004, FR-005)

## Phase 6: Polish

- [ ] T010 Plants, one at a time, each red and then restored: the start of today's code (first three rows), a replaced change added as a second row, and the nine of T013 to T021, in src/gui/composer_session.cpp (SC-004)
- [ ] T011 Read the diff for new visible wording in src/gui/composer_session.cpp: the two texts of FR-009, listed for the owner
- [ ] T012 The tests of MG-4749 and MG-4147 stay green (tests/gui/test_run_controls_stop_sends.cpp, tests/gui/test_mg4147_approval_draft.cpp)

## Phase 7: After the outside reading of 2026-12-26

- [ ] T013 [US4] `resumeRun` gets the model and the question about an imported song before anything changes, and refuses without them, in src/gui/composer_session.cpp; test resumeWithoutItsModelChangesNothing (FR-010)
- [ ] T014 [US1] `withdrawWaiting` in src/orchestration/coordinator.cpp, called by `decideKept`; the row "a change given again is approved" (FR-006)
- [ ] T015 [US1] `setAsideAnother` in src/gui/composer_session.cpp; the row "another change has the same id" (FR-004)
- [ ] T016 [US1] `resumeInfo` refuses a run with the lead composer or one that waits for a decision, and `start` checks its settings first, in src/gui/composer_session.cpp; test leadComposerRunIsNotOffered (FR-011)

- [ ] T017 [US1] `resumeRun` saves changes that are only in memory before it asks anything, in src/gui/composer_session.cpp; test changesOnlyInMemoryAreSavedFirst (FR-012)
- [ ] T018 [US3] Offline work never replaces an earlier change with other music, in src/gui/composer_session.cpp; test offlineWorkDoesNotReplaceAnEarlierChange (FR-005)
- [ ] T019 [US1] Ids are set apart before anything can fail, in src/gui/composer_session.cpp; test earlierChangesStayWhenStoringFails (FR-004)

- [ ] T020 [US3] A role without calls or tokens left keeps its earlier change, in src/gui/composer_session.cpp; test offlineWorkDoesNotReplaceAnEarlierChange, row "no calls left" (FR-005)
- [ ] T021 [US1] An earlier change with the same role and summary stays until the new one is stored, in src/gui/composer_session.cpp; test earlierChangesStayWhenStoringFails, row "the same role and words, other music" (FR-004)

## Phase 8: Found by the tests of 2026-12-26

- [ ] T022 [US1] A run that failed is offered for Resume, in `settleResumeRecord` in src/gui/composer_session.cpp; test changesOnlyInMemoryAreSavedFirst (FR-013)
- [ ] T023 [US1] A run whose window is just taking in an edit waits for it instead of stopping, `settledNote` in src/gui/composer_session.cpp; tests windowBusy (MG-4749) and mg4740 change_under_way

## Dependencies

T001 and T002 first; T004 before all later stories; T010 to T012 last.

**Parallel**: none; the code is in one file and the tests in another, but each test needs its code.

## Implementation Strategy

User Stories 1 and 2 share T004 and end the loss. User Story 3 keeps a finished run as it was.
