# Tasks: MG-2922 Recovery view of an AI song run

**Input**: design documents in `specs/2922-mg-2922-cap-mg-1141-eng/`
**Tests**: requested (FR-005, CTest `backlog.mg2922.ac01`).

## Phase 1: Setup

- [X] T001 Read the MG-2826 work record (src/orchestration/role_run_report.cpp roleWorkRecord) and coordinatorRoles(), defaultSessionRoles(), kReviewerRole, RoleOutcome in include/midigenesis/orchestration/coordinator.h

## Phase 2: Foundational

- [X] T002 Declare `Json roleRecoveryView(const std::vector<std::string>& sessionRoles, const std::vector<RoleOutcome>& outcomes);` in include/midigenesis/orchestration/role_recovery.h with the key list of data-model.md ("all keys always present"; damaged is null without a fallback)

## Phase 3: User Story 1 + 2 (P1) MVP

**Independent test**: `backlog.mg2922.ac01` prints `mg2922_role_recovery_check: OK` and two planted faults `caught`.

- [X] T003 [US1] [US2] Write tests/core_standalone/mg2922_role_recovery_check.cpp first, with synthetic outcomes only: (a) complete run of the default session (every requested role has a model outcome): complete true, optional_skipped equals the runnable roles outside the requested set, in run order; (b) all runnable roles ran: optional_skipped is an empty array; (c) damaged: third requested role in run order has fallback with code "truncated", last two requested roles have no outcome: damaged {role, "truncated"}, damaged_count 1, never_attempted the two roles, recover the three roles in run order; (d) damage with every later role run: never_attempted empty, recover only the damaged role; (e) no damage, one requested role missing: damaged null, recover that role; (f) two damaged roles: the first is recovered, damaged_count 2; (g) a fallback without a code gives "fallback"; (h) an outcome role outside the run order goes to unknown_roles only; oracle `viewOk` recomputes every field independently from the fixture; planted faults: a complete view with optional_skipped emptied, and a damaged view with one never-attempted role dropped from recover, must both fail the oracle
- [X] T004 [US1] [US2] Register `backlog.mg2922.ac01` (program `mg2922_role_recovery_check` on mg_core_tests, links mg_core, PASS_REGULAR_EXPRESSION `mg2922_role_recovery_check: OK`, TIMEOUT 300) in tests/privacy_provider_r7.cmake and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T005 [US1] [US2] Implement roleRecoveryView in src/orchestration/role_recovery.cpp
- [X] T006 [US1] [US2] Re-configure (new source file), build mg_core_tests through the build token, run `^(backlog\.mg2922\.ac01|core\.role_run_report)$` through the test token

## Phase 4: Polish

- [X] T007 Remove RESUME.md in the last commit of MG-2922

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007. Both user stories share one function and one test (one phase).
