# Tasks: MG-509 Reject and retain

**Input**: spec.md, plan.md, data-model.md, contracts/candidate-rejection.md, research.md, quickstart.md
**Tests**: required (test-first). No real-validation step is claimed.

## Phase 1: Setup

- [X] T001 Register source S903 and docs/round3/research/mg-509-reject-and-retain.md; run `python -I scripts/research_check.py`
- [X] T002 Register `core.candidate_rejection_standalone` in tests/candidate_decisions.cmake

## Phase 2: Foundational (test first)

- [X] T003 Write the failing check tests/core_standalone/candidate_rejection_check.cpp (fixture per plan; byte-identity oracle of revisions, branches, blobs and non-rejection events; reopen)
- [X] T004 Declare include/midigenesis/orchestration/candidate_rejection.h and `ws::currentlyRejectedCandidates` plus the event kinds in include/midigenesis/workspace/storage_budget.h; record the red build in .autonomy/evidence/MG-509/red-phase.log

## Phase 3: User Story 1 - Reject, keep the music (P1)

- [X] T005 [US1] Implement `rejectCandidate` (one transaction, fold re-read inside, "rationale <= 2000 bytes", person only, not read-only) in src/orchestration/candidate_rejection.cpp
- [X] T006 [US1] Implement `candidateDisposition` and `rejectedCandidates` (fold in event order) in src/orchestration/candidate_rejection.cpp
- [X] T007 [US1] Assert one record, payload fields, byte-identical material and disposition after reopening in tests/core_standalone/candidate_rejection_check.cpp

## Phase 4: User Story 2 - Restore (P1)

- [X] T008 [US2] Implement `reinstateCandidate` (material must load; current rejection required) in src/orchestration/candidate_rejection.cpp
- [X] T009 [US2] Assert reject -> restore -> reject history order, promotion of a rejected candidate still allowed, refusals (double reject, restore when open, assistant, read-only, long reason) in tests/core_standalone/candidate_rejection_check.cpp

## Phase 5: User Story 3 - Explicit cleanup only (P2)

- [X] T010 [US3] Implement `rejectionOptions` and fold rejections into the MG-389 `rejected` mark (src/workspace/storage_budget.cpp, `currentlyRejectedCandidates`)
- [X] T011 [US3] Assert options for an eligible rejected candidate (exact plan) and for one kept as an alternative (reasons), cleanup removes exactly the plan, the rejection record survives, restore after cleanup refused, in tests/core_standalone/candidate_rejection_check.cpp

## Phase 6: Studio entry (FR-008)

- [X] T012 Extend tests/gui/test_candidate_decisions_panel.cpp: Alt+J rejects with the reason, row reads "rejected", options text shown, Alt+R restores
- [X] T013 Extend src/gui/candidate_decisions_panel.{h,cpp} (reason field, Reject Alt+J, Restore Alt+R, status column, options text); update docs/round3/ux/{capability-map.md,keyboard.md} and regenerate the inventory

## Phase 7: Polish

- [X] T014 Release build, targeted tests plus MG-389/MG-507/MG-508 regressions, Qt-free core Release build and core tests; logs under .autonomy/evidence/MG-509/

## Dependencies

T001-T002 -> T003-T004 -> US1 -> US2 -> US3 -> T012-T013 -> T014.

## Implementation strategy

MVP is US1 + US2 in the core; US3 wires the explicit options; the panel exposes all three.
