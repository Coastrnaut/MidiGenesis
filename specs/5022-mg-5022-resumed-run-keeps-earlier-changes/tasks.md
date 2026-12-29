# Tasks: A resumed run keeps the earlier changes

**Input**: Design documents from `specs/5022-mg-5022-resumed-run-keeps-earlier-changes/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for by the acceptance and SC-004

## Phase 1: Setup

- [x] T001 (`closeout/boxes-gate12.md` at 6ce317f03b; tests/qt/CMakeLists.txt:2525, backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) Register `backlog.mg5022.earlier_changes_stay` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 (`closeout/boxes-gate12.md` at 6ce317f03b; the six backlog.mg5022.* green in gate 11, MG-1807 run 20261228T052659Z) The set of carried ids and the helpers `keepInRun` and `keptWaiting` in src/gui/composer_session.h and src/gui/composer_session.cpp

## Phase 3: User Story 1 - Cancel a resumed run and still decide everything (P1)

**Goal**: every earlier change stays listed and decidable after Cancel.

**Independent Test**: resumedRunKeepsEarlierChanges, rows "Cancel run" and "Cancel run, then the studio is opened again"

- [x] T003 (`closeout/small-g14-runs/`: red in A-run.log on 69ac74aed6; green in E-run.log at 9e52859469) [US1] Test resumedRunKeepsEarlierChanges with its first two rows in tests/gui/test_run_controls_stop_sends.cpp, red on the code before this feature (SC-001, SC-002). Old code: 69ac74aed6 (gate 10), the last gated commit without MG-4489, MG-4519, MG-4986 and MG-5022; with this branch's tests/gui/test_run_controls_stop_sends.cpp as it is, target `mg_studio_tests`, in one build with MG-4489's T003; run `mg_studio_tests test_run_controls_stop_sends resumedRunKeepsEarlierChanges`
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US1] `start` fills the kept changes from the earlier run and marks them, in src/gui/composer_session.cpp (FR-001, FR-002)
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US1] `finishRefresh` counts them in the end text, and the running status leaves them out, in src/gui/composer_session.cpp (FR-007)
- [x] T006 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US1] `approveRow` withdraws the undecided ones, and `waitingUnstored` doesn't count them, in src/gui/composer_session.cpp (FR-006, FR-008)

## Phase 4: User Story 2 - The program stops during a resumed run (P1)

**Goal**: the song's record names them at every moment of the run.

**Independent Test**: the third row of the test, and its look at the song between the first and the second role

- [x] T007 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US2] The look at the song's record during the run, and the row "the studio closes during the resumed run", in tests/gui/test_run_controls_stop_sends.cpp (FR-001, FR-003)

## Phase 5: User Story 3 - A resumed run that finishes shows its own result (P2)

**Goal**: one row for each change, none from before.

**Independent Test**: the row "the resumed run finishes"

- [x] T008 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US3] The row "the resumed run finishes" in tests/gui/test_run_controls_stop_sends.cpp (SC-003)
- [x] T009 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US3] `keepAnswerNow` replaces in place and `finishRefresh` drops the rest after a completed run, in src/gui/composer_session.cpp (FR-004, FR-005)

## Phase 6: Polish

- [ ] T010 Plants, one at a time, each red and then restored: the start of today's code (first three rows), a replaced change added as a second row, and one for each of T013 to T023: 13 in all, in src/gui/composer_session.cpp (SC-004)
- [x] T011 (`closeout/converge-small-g14.md` at df291d4928, by reading; the four texts approved on 2026-12-27) Read the diff for new visible wording in src/gui/composer_session.cpp: the four texts of FR-009, listed for the owner
- [x] T012 (`closeout/boxes-gate12.md` at 6ce317f03b; all backlog.mg4749.*, test_mg4147_approval_draft and backlog.mg_4147.ac01 to ac03 green in gate 11, MG-1807 run 20261228T052659Z) The tests of MG-4749 and MG-4147 stay green (tests/gui/test_run_controls_stop_sends.cpp, tests/gui/test_mg4147_approval_draft.cpp)

## Phase 7: After the outside reading of 2026-12-26

- [x] T013 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.no_model_no_change green in gate 11, MG-1807 run 20261228T052659Z) [US4] `resumeRun` gets the model and the question about an imported song before anything changes, and refuses without them, in src/gui/composer_session.cpp; test resumeWithoutItsModelChangesNothing (FR-010)
- [x] T014 (`closeout/boxes-gate12.md` at 6ce317f03b; its row in backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US1] `withdrawWaiting` in src/orchestration/coordinator.cpp, called by `decideKept`; the row "a change given again is approved" (FR-006)
- [x] T015 (`closeout/boxes-gate12.md` at 6ce317f03b; its row in backlog.mg5022.earlier_changes_stay green in gate 11, MG-1807 run 20261228T052659Z) [US1] `setAsideAnother` in src/gui/composer_session.cpp; the row "another change has the same id" (FR-004)
- [x] T016 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.lead_composer_not_offered green in gate 11, MG-1807 run 20261228T052659Z; the waiting plan by the reader's reading) [US1] `resumeInfo` refuses a run with the lead composer or one that waits for a decision, and `start` checks its settings first, in src/gui/composer_session.cpp; test leadComposerRunIsNotOffered (FR-011)

- [x] T017 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.saved_before_resume green in gate 11, MG-1807 run 20261228T052659Z) [US1] `resumeRun` saves changes that are only in memory before it asks anything, in src/gui/composer_session.cpp; test changesOnlyInMemoryAreSavedFirst (FR-012)
- [x] T018 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.offline_work_stays_apart green in gate 11, MG-1807 run 20261228T052659Z) [US3] Offline work never replaces an earlier change with other music, in src/gui/composer_session.cpp; test offlineWorkDoesNotReplaceAnEarlierChange (FR-005)
- [x] T019 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.storing_fails green in gate 11, MG-1807 run 20261228T052659Z) [US1] Ids are set apart before anything can fail, in src/gui/composer_session.cpp; test earlierChangesStayWhenStoringFails (FR-004)

- [x] T020 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.offline_work_stays_apart green in gate 11, MG-1807 run 20261228T052659Z) [US3] A role without calls or tokens left keeps its earlier change, in src/gui/composer_session.cpp; test offlineWorkDoesNotReplaceAnEarlierChange, row "no calls left" (FR-005)
- [x] T021 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.storing_fails green in gate 11, MG-1807 run 20261228T052659Z) [US1] An earlier change with the same role and summary stays until the new one is stored, in src/gui/composer_session.cpp; test earlierChangesStayWhenStoringFails, row "the same role and words, other music" (FR-004)

## Phase 8: Found by the tests of 2026-12-26

- [x] T022 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg5022.saved_before_resume green in gate 11, MG-1807 run 20261228T052659Z) [US1] A run that failed is offered for Resume, in `settleResumeRecord` in src/gui/composer_session.cpp; test changesOnlyInMemoryAreSavedFirst (FR-013)
- [x] T023 (`closeout/boxes-gate12.md`, T023 met; `closeout/small-g14-runs/names-ctest.log` at 41fc77d7d2: backlog.mg4749.window_busy and .change_under_way green) [US1] A run whose window is just taking in an edit waits for it instead of stopping, `settledNote` in src/gui/composer_session.cpp; tests windowBusy and backlog.mg4749.change_under_way (both MG-4749)
- [x] T024 (`closeout/reading-5022-row.md`, question 5; `closeout/small-g14-runs/F1-run.log` at 41fc77d7d2: three runs, three rows each, green) [US1] Test approvedChangeStaysUntilGivenAgain in tests/gui/test_run_controls_stop_sends.cpp, for the edge case of a change approved before the resume (FR-001, FR-004), with the rows "cancelled before its role", "cancelled while its role starts" and "the resumed run finishes". It guards what the program does already; its plant is `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5022-plant-14-approved-left-out.patch`, not run (T010)

## Dependencies

T001 and T002 first; T004 before all later stories; T010 to T012 last.

**Parallel**: none; the code is in one file and the tests in another, but each test needs its code.

## Implementation Strategy

User Stories 1 and 2 share T004 and end the loss. User Story 3 keeps a finished run as it was.
