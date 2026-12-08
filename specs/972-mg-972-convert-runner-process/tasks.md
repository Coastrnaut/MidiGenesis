# Tasks: Convert the runner and process harnesses (MG-972)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/registration.md

## Phase 1: Setup

- [x] T001 Record the CTest property snapshot of the nine converted tests before the change (mutation_driver `props-snapshot`) in specs/972-mg-972-convert-runner-process/evidence/properties-main.txt

## Phase 2: Foundational

- [x] T002 Write the planted-root builder, subprocess helpers and the case dispatcher of tests/r6/runner/runner_harness.cpp (plant.py rules, `freeze.py --write` subprocess, read-only cleanup)

## Phase 3: User Story 1 - runner checks in C++ (P1)

**Independent test**: `ctest -R "^governance\.r6_(runner.*|claim_table_rules_frozen)$"` passes.

- [x] T003 [US1] Cases runner, method_gate, raw_p_only, wrong_build in tests/r6/runner/runner_harness.cpp (assertion ids RN, MGT, RP, WB)
- [x] T004 [US1] Cases bin_root, claim_table_rules_frozen, refuses_changed_hash, null_report in tests/r6/runner/runner_harness.cpp (BR, CT, RH, NR)
- [x] T005 [US1] Register the program with mg_r7_converted_test and the eight add_test lines with unchanged properties in tests/governance/CMakeLists.txt
- [ ] T006 [US1] Assertion maps specs/972-mg-972-convert-runner-process/evidence/<test>.assertion-map.md for the eight old files (one row per old assertion)
- [ ] T007 [US1] Mutation cases and runner specs/972-mg-972-convert-runner-process/evidence/mutation-run.cmake and runner.mutation-cases.txt (scratch copy of the needed repository parts; old file and new case on the same mutated copy); log in runner.mutation-log.txt
- [ ] T008 [US1] Delete tests/r6/runner/test_{runner,method_gate,raw_p_only,wrong_build,bin_root,claim_table_rules,refuses_changed_hash,null_report}.py in the commit with T006/T007 evidence

## Phase 4: User Story 2 - test-list check in CMake (P2)

**Independent test**: `ctest -R "^governance\.r6_test_lists_per_area$"` passes.

- [x] T009 [US2] tests/r6/process/test_lists_per_area.cmake (layout rules, three planted problems, snapshot names with the skip conditions)
- [x] T010 [US2] Registration in tests/governance/CMakeLists.txt (SCRIPT form, same guard, no properties)
- [ ] T011 [US2] Assertion map and mutation cases for the test-list check in specs/972-mg-972-convert-runner-process/evidence/test_lists_per_area.*; delete tests/r6/process/test_test_lists_per_area.py with them

## Phase 5: User Story 3 - retained tests unchanged (P3)

- [ ] T012 [US3] Confirm tests/r6/runner/test_deviation.py and test_unvalidated_method.py, the helpers and their registrations are unchanged (git diff) and their CTests pass

## Phase 6: Polish

- [ ] T013 Property snapshot after the change and `props-compare` against T001 in specs/972-mg-972-convert-runner-process/evidence/properties-branch.txt
- [ ] T014 Confirm `git diff main -- tests/r6/runner/fixtures tests/r6/process/test-names-before-split.txt` is empty (FR-007); run `^(governance\.r6_runner_.*|governance\.r6_test_lists_per_area|governance\.r6_runner|governance\.r6_claim_table_rules_frozen)$`, `^(governance|docs)\.` and governance.r7_test_oracle_allowlist; update docs/lab/engineering/rounds/round8/round8-inventory-draft.md only if it names a deleted file as pending (no other doc edits)

## Dependencies

T001 before T005/T010; T002 before T003/T004; T006/T007 before T008; T011 needs T009/T010; T013/T014 last. US1 and US2 are independent.
