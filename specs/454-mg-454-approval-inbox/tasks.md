# Tasks: MG-454 Approval inbox

**Input**: spec.md, plan.md, data-model.md, contracts/approval-inbox.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.approval_inbox` in tests/composer_review.cmake
- [X] T002 [P] Register source S812 and write docs/round3/research/mg-454-approval-inbox.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/approval_inbox.h with failing stubs in src/orchestration/approval_inbox.cpp
- [X] T004 Write tests/core_standalone/approval_inbox_check.cpp (guided + collaborative sessions on tests/core_standalone/session_mode_fixture.h) and tests/gui/test_approval_inbox_panel.cpp; record the red phase in .autonomy/evidence/MG-454/

## Phase 3: User Story 1 - Everything waiting, in musical order (P1)

- [X] T005 [US1] Implement buildApprovalInbox (plan, patch and milestone items; "sort: stage order, whole song first, fromBar, queue, createdAt"; tracks from the stored patch; stale vs the session branch head; notes for unreadable sessions) and item text

## Phase 4: User Story 2 - Durable approve / reject (P1)

- [X] T006 [US2] Implement ApprovalInboxActions::decide (person check, orch.inbox.gone re-read, decidePlanFor / decideCandidate on the session branch / decideMilestone)

## Phase 5: User Story 3 - Compare (P2)

- [X] T007 [US3] Implement compareCandidates (exact patch operations only in A / only in B / both, base-A-B measures, orch.inbox.compare)

## Phase 6: Panel and polish

- [X] T008 Implement src/gui/approval_inbox_panel.{h,cpp} (text rows, Approve Alt+A, Reject Alt+R, Compare Alt+C, Compare with, Refresh, rationale, status)
- [X] T009 [P] Capability map rows (docs/round3/ux/capability-map.md)
- [X] T010 Release build, targeted ctest (with guided/collaborative regressions), core-only build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-454/

## Dependencies

T003 -> T004 -> US1 -> US2 -> US3 -> panel.

## Optional real validation (not automated, not claimed)

Owner walkthrough once the shell hosts the inbox.

## Phase 7: Convergence

- [X] T011 Exercise a collaborative milestone in review in tests/core_standalone/approval_inbox_check.cpp: listed at stage approval and approved through ApprovalInboxActions per FR-001/FR-004 (partial)
- [X] T012 Assert in tests/core_standalone/approval_inbox_check.cpp that a read-only workspace lists the inbox but refuses decisions with nothing stored per spec Edge Cases (partial)
