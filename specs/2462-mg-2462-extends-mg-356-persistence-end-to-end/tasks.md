# Tasks: MG-2462 Extends MG-356 Persistence end-to-end

**Input**: `specs/2462-mg-2462-extends-mg-356-persistence-end-to-end/` (plan, spec, research, data-model, contracts/review-list.md, quickstart)

**CTest regex (feature)**: `^backlog\.r8_189\.ac0[23]$` · **Regression**: `test_workspace_persistence_e2e`

AC-1 is withdrawn (spec, Session 2026-12-30): the former tasks T002 to T005 (review list, folding, retry_fold_check) are dropped.

- [x] T001 (log: closeout/logs-group-2/2462-green-dd9c9070a8.log, backlog.r8_189.ac02 and ac03, dd9c9070a8; read: reads-night-2.md section 28) Register `test_workspace_persistence_equivalence`, `backlog.r8_189.ac02` and `backlog.r8_189.ac03` in tests/workspace_saving.cmake beside the MG-356 test, with its environment and TIMEOUT 600
- [x] T006 [US2] Optional third argument `close` or `kill` in tests/tools/workspace_e2e_child.cpp: a checkpoint at the start, the line `NOTES <json>`, and for `close` the normal close (exit code 0 only when it was clean); without the argument the child behaves as before
- [x] T007 (log: closeout/logs-group-2/2462-green-dd9c9070a8.log, backlog.r8_189.ac02, dd9c9070a8; read: reads-night-2.md section 28) [P] [US2] `pendingQueues()` in tests/support/persistence_fingerprint.h: waiting proposals, requests that need a decision with their choices, and tasks, by role, scope and status
- [x] T008 [US2] `closedAndKilledAreEqual` (8 stages) and `comparisonNoticesDifferences` in tests/workspace_qt/test_workspace_persistence_equivalence.cpp (FR-005, FR-007, FR-008; stage `dispatched`: one uncertain request with Retry and Abandon, one log line)
- [x] T009 (log: closeout/logs-group-2/2462-green-dd9c9070a8.log, backlog.r8_189.ac03, dd9c9070a8; read: reads-night-2.md section 28) [P] [US3] tests/support/independent_notes.h: note rows of the head of main, with SQLite and JSON only (FR-006)
- [x] T010 (log: closeout/logs-group-2/2462-green-dd9c9070a8.log, backlog.r8_189.ac03, dd9c9070a8; read: reads-night-2.md section 28) [US3] `notesReadBackFromTheFile` (8 stages, both endings) and `readerNoticesOneChangedNote` in the same test (FR-006, FR-007)
- [x] T011 Run the feature and regression tests through the test token (quickstart.md)

## Dependencies

T001, T006, T007 -> T008; T009 -> T010; T011 last.
