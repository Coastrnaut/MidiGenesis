# Tasks: Per-role output budget with planned and granted allowances (MG-2980)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-output-budget.md, quickstart.md
**Tests**: requested by the spec (FR-009): one check program with an oracle, a counting mock provider and three planted
faults.

## Phase 1: Setup

- [ ] T001 Declare `RoleOutputRequest` (role "non-empty, unique", planned ">= 1", minimum "absent = planned; 1..planned", enabled default true), `RoleGrant`, `RoleOutputPlan`, the plan/JSON/card functions and `RoleOutputBudgetProvider` in include/midigenesis/orchestration/role_output_budget.h

## Phase 2: Foundational

- [ ] T002 Implement `roleOutputRequestsFromJson` (absent minimum = planned) and the plan input refusals `orch.output_budget.limit|planned|minimum|role` in src/orchestration/role_output_budget.cpp

## Phase 3: User Story 1 - planned and granted shown (P1)

- [ ] T003 [US1] Implement `planRoleOutputBudget` (plan order; full, reduced_to_rest, budget_exhausted), `roleOutputPlanJson` (schema mg.role_output_budget/1, limit, total_granted, rest, roles; reason only for reduced and skipped) and `roleOutputCard` in src/orchestration/role_output_budget.cpp
- [ ] T004 [US1] Oracle fixtures for US1-1..3 and SC-004 in tests/core_standalone/role_output_budget_check.cpp

## Phase 4: User Story 2 - skipped roles give a reason (P1)

- [ ] T005 [US2] Disabled role (reason disabled, takes nothing), budget_exhausted then a later role granted, refused inputs and the old-route entry without a minimum, in tests/core_standalone/role_output_budget_check.cpp

## Phase 5: User Story 3 - no send above a grant (P1)

- [ ] T006 [US3] Implement `RoleOutputBudgetProvider::send` (mutex; refusals bad_request, unknown_role, skipped, over_grant, exhausted with LimitExceeded and nothing sent; reservation kept) in src/orchestration/role_output_budget.cpp
- [ ] T007 [US3] Guard scenarios with a counting mock provider (US3-1..4; mock count unchanged on refusal) in tests/core_standalone/role_output_budget_check.cpp

## Phase 6: User Story 4 - planted faults rejected (P1)

- [ ] T008 [US4] Planted reason_dropped, reduced_as_planned (plan views) and guard_forwards (a guard that passes an over-grant send), judged by the same oracle, printing `caught planted: <name>`, in tests/core_standalone/role_output_budget_check.cpp

## Phase 7: Polish

- [ ] T009 Register `orchestration.role_output_budget` in tests/core/CMakeLists.txt and add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T010 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `mg.role_output_budget/1` (check mode: 0 defects)
- [ ] T011 Build mg_core_tests and run `^orchestration\.role_output_budget$` plus `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T006 -> T007; T008 after T004-T007; T009 -> T010 -> T011. One test file: no [P].

## Implementation strategy

MVP = US1 (T001-T004); US2-US4 complete the acceptance.
