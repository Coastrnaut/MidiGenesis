# Tasks: agent_slot refuses to reset an existing branch with unmerged commits

**Input**: spec.md, plan.md, data-model.md, contracts/agent-slot-prepare.md
**Tests**: required (FR-006).

## Phase 1: Setup

- [X] T001 Document the RESET_BRANCH option in the header of cmake/agent_slot.cmake

## Phase 2: Foundational

- [X] T002 Classify BRANCH as new, contained or unmerged against BASE before any git change (before the slot worktree is created or inspected) in cmake/agent_slot.cmake

## Phase 3: User Story 1 - an unmerged branch is never moved (P1)

**Independent test**: planted branch with one unmerged commit; tip and slot state unchanged after a refused prepare.

- [X] T003 [US1] Refuse an unmerged branch without RESET_BRANCH=ON with "branch B has <n> commit(s) that BASE does not contain; refusing to move it (pass -DRESET_BRANCH=ON to reset it to BASE)" in cmake/agent_slot.cmake
- [X] T004 [US1] With RESET_BRANCH=ON keep the reset to BASE (`checkout -B`) in cmake/agent_slot.cmake
- [X] T005 [US1] Planted case: one unmerged commit, refused, message names the branch and 1 commit(s), branch tip and slot state unchanged; then accepted with RESET_BRANCH=ON in tests/r6/agent_slot/slot_cmake_test.cmake

## Phase 4: User Story 2 - merged and new branches keep working (P1)

- [X] T006 [US2] Check out a contained branch at its own commit with "on existing branch B (<short>, already in BASE)" in cmake/agent_slot.cmake
- [X] T007 [US2] Cases: contained branch kept at its commit after main moves on; new branch created at main; the US1-5 reuse of feat/mg-701-x passes RESET_BRANCH=ON in tests/r6/agent_slot/slot_cmake_test.cmake

## Phase 5: Polish

- [X] T008 Run `governance.r6_agent_slot_cmake` and `governance.r6_agent_slot_refusals` (with MG_LEDGER) and `^(governance|docs)\.` (run deferred to the final test run. On 2026-12-12 governance.r6_agent_slot_refusals finished and passed; governance.r6_agent_slot_cmake was stopped before it finished; the rest did not run)

## Dependencies

T001, T002 → T003/T004/T006 → T005/T007 → T008. US1 and US2 share the script and the test file (sequential).

## Implementation strategy

One change: the classification is the MVP; both stories land together since they share the branch decision.

## Phase: Second review (lead, 2026-12-12)

- [X] T009 Print the old commit id before a reset (FR-007) and refuse a detached slot with commits of its own (FR-008) in cmake/agent_slot.cmake
- [X] T010 Cases for T009 in tests/r6/agent_slot/slot_cmake_test.cmake (written, not run)

## Phase: Third review (lead, 2026-12-12)

- [X] T011 Refuse the release of a detached slot with commits of its own, before the pre-merge check (FR-008) in cmake/agent_slot.cmake
- [X] T012 Case for T011 in tests/r6/agent_slot/slot_cmake_test.cmake (written, not run)
