# Tasks: Proposals never change the song, fixed role tools (MG-2588)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/fixed-tools.md

## Phase 1: User Story 1 - propose commands (P1)

**Independent test**: every propose command stores a proposal and the song stays the same.

- [ ] T001 [US1] Mode catalogue in tests/cli/studio/roles/propose_only_check.cpp: walk the registration table, record completeness, one exercise per propose command, a planted command (FR-001, FR-002, FR-003, SC-001, SC-002)
- [ ] T002 [US1] Register backlog.r8_315.ac01 in tests/cli/studio/roles/roles.cmake (SC-001)

## Phase 2: User Story 2 - fixed tools (P1)

**Independent test**: a planted call outside the list runs nothing; a changed list is not sent.

- [ ] T003 [US2] Fixed list and offersFixedTools in include/midigenesis/orchestration/role_tool_session.h and src/orchestration/roles/role_tool_session.cpp (FR-004)
- [ ] T004 [US2] The budget guard refuses a changed list with `orch.role.tools_changed` in src/orchestration/roles/role.cpp (FR-005)
- [ ] T005 [US2] Mode fixed in tests/cli/studio/roles/propose_only_check.cpp for the 20 roles and a runner that changes the list; register backlog.r8_315.ac02 (FR-004 to FR-007, SC-003)

## Phase 3: Polish

- [ ] T006 Rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv; build; quickstart.md; governance checks

## Dependencies

T001 -> T002; T003 -> T004 -> T005; T006 last. The two stories are independent. MVP: T001, T002.
