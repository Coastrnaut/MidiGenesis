# Tasks: MG-366 Manual edit synchronization

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-sync.md
**Tests**: required (test-first; red phase in `.autonomy/evidence/MG-366/`).

## Phase 1: Setup

- [X] T001 Declare the contract API with stubs in include/midigenesis/orchestration/edit_sync.h and src/orchestration/edit_sync.cpp
- [X] T002 Register `core.edit_sync` (tests/core_standalone/edit_sync_check.cpp) in tests/CMakeLists.txt

## Phase 2: User Story 1 - manual edits always win (P1)

- [X] T003 [P] [US1] tests/unit/test_edit_sync.cpp: candidate stored, manual edit in the same cell through SyncedDocument; approving the original candidate is refused (ws.service.stale) and an agent commit with the old base token is refused; the accepted version still has the manual edit
- [X] T004 [P] [US1] tests/core_standalone/edit_sync_check.cpp: SyncedDocument edit runs a pass; stale approval refused
- [X] T005 [US1] Red phase log

## Phase 3: User Story 2 - re-evaluation after each gesture (P1)

- [X] T006 [P] [US2] Add to tests/unit/test_edit_sync.cpp: chorus bass and verse drum candidates; a verse edit -> bass rebased (approval keeps the edit), drums staged for review, report counts; undo -> pass against the undone version; redo; switchBranch to a draft branch -> pass against its head; task stale labels for the drum task
- [X] T007 [US2] Implement synchronize (task labels via MG-364 between previous and new head; pending candidates via MG-365 rebaseCandidate) and SyncedDocument (edit, undo, redo, switchBranch) in src/orchestration/edit_sync.cpp

## Phase 4: User Story 3 - safe to repeat (P2)

- [X] T008 [P] [US3] Add repeated-pass idempotency (no new events), read-only report (stored=false), refused gesture -> no pass, branch heads moved only by gestures
- [X] T009 [US3] Implement the read-only and refusal paths

## Phase 5: Polish

- [X] T010 Research note docs/round3/research/mg-366-manual-edit-synchronization.md; source S634; research checks
- [X] T011 Release and core builds; targeted tests; logs; commit

## Phase 6: Convergence

- [X] T012 Build the sync tasks from a durable MG-359 session (syncTasksFor: readSetFor reads, ingestScopeOf scope, final states) in include/midigenesis/orchestration/edit_sync.h with syncTasksFromADurableSession in tests/unit/test_edit_sync.cpp, per Assumptions (tasks supplied by sessions) (partial)
