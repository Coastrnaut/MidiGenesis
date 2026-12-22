# Tasks: Role commitment record with declared cross-track dependencies (MG-3055)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-commitments.md, quickstart.md
**Tests**: requested by the spec (FR-008): one check program with an oracle and three planted checks.

## Phase 1: Setup

- [ ] T001 Declare `RoleCommitment` (role, writes, merge_position "integer >= 1", depends_on optional "absent = not declared"), `RoleCommitmentRecord` (schema `mg.role_commitments/1`, base_tracks, roles) and the three functions in include/midigenesis/orchestration/role_commitments.h

## Phase 2: Foundational

- [ ] T002 Implement `parseRoleCommitments` with refusals `orch.commitments.malformed`, `orch.commitments.schema`, `orch.commitments.position` and `roleCommitmentsToJson` (omits `depends_on` when not declared) in src/orchestration/role_commitments.cpp

## Phase 3: User Story 1 - each role's declared dependencies are checked (P1)

**Independent test**: planted three-role record; every dependency classed with the expected outcome and reason.

- [ ] T003 [US1] Implement `checkRoleCommitments`: met by the last writer with a smaller position (empty writes = every track), else base song; unmet reasons in order self_dependency, later_writer, missing_track; duplicates once; roles ordered by position then name; findings and ok, in src/orchestration/role_commitments.cpp
- [ ] T004 [US1] Write the oracle fixtures (US1 scenarios 1-6, duplicate, case-sensitive name, empty write list, base-then-later-rewrite) and judge the real check in tests/core_standalone/role_commitments_check.cpp

## Phase 4: User Story 2 - stored records replay unchanged (P1)

- [ ] T005 [US2] Add the stored-record fixture without `depends_on` (ok, every role not declared, written back byte-identical), the empty-list role (declared, no dependencies) and the malformed refusals to tests/core_standalone/role_commitments_check.cpp

## Phase 5: User Story 3 - planted checks are rejected (P1)

- [ ] T006 [US3] Add planted checks all_met, any_writer and missing_field_refused, judged by the same oracle; each must fail and print `caught planted: <name>`, in tests/core_standalone/role_commitments_check.cpp

## Phase 6: Polish

- [ ] T007 Register `orchestration.role_commitments` (mg_test_program mg_core_tests role_commitments_check, PASS_REGULAR_EXPRESSION "role_commitments_check: OK") in tests/core/CMakeLists.txt and add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T008 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `mg.role_commitments/1` and run the check mode (0 defects)
- [ ] T009 Build mg_core_tests and run `^orchestration\.role_commitments$` plus `^governance\.(interface_index|r6_test_honesty)$` per quickstart.md

## Dependencies

T001 -> T002 -> T003 -> T004..T006 -> T007 -> T008 -> T009. US2 and US3 depend on US1's check; all touch one test file, so no [P].

## Implementation strategy

MVP = US1 (T001-T004); US2 and US3 complete the acceptance (planted rejection).
