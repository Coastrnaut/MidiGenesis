# Tasks: A self-check with other programs keeps a registered run's self-check record

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/selfcheck-keeps-record.md, quickstart.md
**Tests**: first, with made-up run folders only. Boxes are ticked from a build or test log, its name and sha beside them.

## Phase 1: Setup

- [ ] T001 Add tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp as a program of `mg_core_tests` and the test `evidence.selfcheck_keeps_record` to tests/r6/experiments.cmake

## Phase 2: Foundational

- [ ] T002 In tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp, the made-up root, a run folder with a given record and observation, and one self-check of it with the files before and after (SKR-000)

## Phase 3: User Story 1 - The registered record stays (P1)

**Independent test**: SKR-001 to SKR-004

- [ ] T003 [US1] Tests SKR-001 to SKR-004 of the contract in the same file
- [ ] T004 [US1] In tools/evidence/selfcheck.cpp and selfcheck.h, decide by data-model.md before the checks and write neither file when the record is kept (FR-001, FR-002, FR-003)
- [ ] T005 [US1] In tools/evidence/registry_commands.cpp, the two notes of the contract on the error output (FR-004)

## Phase 4: User Story 2 - Every other self-check saves its result as before (P1)

**Independent test**: SKR-005 to SKR-007

- [ ] T006 [US2] Tests SKR-005 to SKR-007 of the contract in tests/evidence/selfcheck_keeps/selfcheck_keeps.cpp (FR-005)

## Phase 5: Polish

- [ ] T007 Add `evidence.selfcheck_keeps_record` to `MG_GATE_JOINED_TESTS` in tests/gate_scope.cmake; it leaves the list when it takes over 10 s
- [ ] T008 Red run on the tests' commit and green run on the tip: quickstart.md steps 1 and 2, logs named here; each shows the test's name
- [ ] T009 The tests that must not change pass: quickstart.md step 3 (FR-006, SC-003), log named here
- [ ] T010 The owner approves the two notes of contracts/selfcheck-keeps-record.md
- [ ] T011 A row for the test in tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv, in a last commit of their own

## Dependencies

T001 → T002 → T003, T006, T007 (tests) → T004, T005 (code) → T008, T009 → T011. T010 stands alone. Nothing runs in parallel.
Smallest useful part: phases 1 to 3.
