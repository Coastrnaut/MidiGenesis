# Tasks: Proposal review guard (MG-1581)

## Phase 1: Tests

- [x] T001 Write tests/core_standalone/proposal_review_check.cpp with modes partial (AC-1/2), scope (AC-3), brief (AC-4), cell (AC-5), and register the four `backlog.cap_0208.*` tests (pass on "proposal_review_check <mode>: OK") in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - partial accept (P1)

**Goal**: usable parts applied, clashing parts pending and linked, clash bars named. **Independent test**: `backlog.cap_0208.ac01_partial_accept_of_clashing_proposal`.


- [x] T002 [US1] Declare ClashSplit, PartialAccept, splitClashingProposal, acceptNonClashingParts in include/midigenesis/orchestration/proposal_review.h; implement in src/orchestration/proposal_review.cpp; the message is "bar N clashes with changes made since the proposal; K part(s) stay pending" and the refusal "nothing was applied: " + that message; the `proposal.partial` record (source, applied, pending, clashBars, actor "user"/"agent:<role>"/"system", revision) is written in the version's own store transaction (FR-001..FR-003)

## Phase 3: User Story 4 - one conflict per cell (P1)

**Goal**: one conflict per cell; the chosen edit applied, the other recorded as declined. **Independent test**: `backlog.cap_0208.ac05_role_edit_conflict_one_cell`.


- [x] T003 [US4] CellConflict, RoleEditChoice, roleEditConflicts, chooseRoleEdit in the same files; the later edit is the one deferred against the earlier; `proposal.declined` (chosen, chosenHash, declined, declinedHash, reasons, actor, revision) is written in the version's own transaction; unknown ids are refused with `review.unknown_edit` before anything is stored (FR-005, FR-006)

## Phase 4: User Story 2 - menu and toolbar (P2)

**Independent test**: `backlog.cap_0208.ac03_regenerate_scope_same_from_menu_and_toolbar`.


- [x] T004 [US2] `contextActionRequest` and `toolbarTarget` in include/midigenesis/orchestration/contextual_actions.h and src/orchestration/contextual_actions.cpp; use them in src/gui/context_ai_actions.cpp `openAction` and `runFromToolbar` (FR-004)

## Phase 5: User Story 3 - brief and plan (P2)

**Independent test**: `backlog.cap_0208.ac04_brief_plan_conflict_choice_recorded`.


- [x] T005 [US3] Test only: the brief mode uses tests/orchestration/recheck/plan_brief_common.h (FR-007)

## Phase 6: Polish

- [x] T006 Build `mg_core_tests` (and the GUI target for T004) through the build token; run `^backlog\.cap_0208\.`; record here

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. T004 and T005 touch different files from T002/T003 and could run in parallel
after T001 ([P] not marked because the work is done).

## Implementation strategy

MVP: US1 (partial accept), then US4 (one conflict per cell); US2 and US3 are thin (a shared builder, a test on passed
work).

## Results (2026-12-19)

Built targets `mg_core_tests` and `mg_gui` (agent-ninja-release, build token). Ran `ctest -R "^backlog\.cap_0[25][0-9][0-9]b?\."` through the test pool: 32 of 32 passed, including this feature's own tests. Under the coordinator's minimal-build rule (owner, 2026-12-18: own tests only) the wider suites named above are left to the batch gate.
