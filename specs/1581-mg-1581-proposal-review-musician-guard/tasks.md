# Tasks: Proposal review guard (MG-1581)

## Phase 1: Tests

- [ ] T001 Write tests/core_standalone/proposal_review_check.cpp with modes partial (AC-1/2), scope (AC-3), brief (AC-4), cell (AC-5), and register the four `backlog.cap_0208.*` tests (pass on "proposal_review_check <mode>: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - partial accept (P1)

- [ ] T002 [US1] Declare ClashSplit, PartialAccept, splitClashingProposal, acceptNonClashingParts in include/midigenesis/orchestration/proposal_review.h; implement in src/orchestration/proposal_review.cpp (FR-001..FR-003)

## Phase 3: User Story 4 - one conflict per cell (P1)

- [ ] T003 [US4] CellConflict, RoleEditChoice, roleEditConflicts, chooseRoleEdit in the same files (FR-005, FR-006)

## Phase 4: User Story 2 - menu and toolbar (P2)

- [ ] T004 [US2] `contextActionRequest` and `toolbarTarget` in include/midigenesis/orchestration/contextual_actions.h and src/orchestration/contextual_actions.cpp; use them in src/gui/context_ai_actions.cpp `openAction` and `runFromToolbar` (FR-004)

## Phase 5: User Story 3 - brief and plan (P2)

- [ ] T005 [US3] Test only: the brief mode uses tests/orchestration/recheck/plan_brief_common.h (FR-007)

## Phase 6: Polish

- [ ] T006 Build `mg_core_tests` (and the GUI target for T004) through the build token; run `^backlog\.cap_0208\.`; record here

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
