# Tasks: The gate's one-at-a-time tests take less time, with every check kept

**Input**: Design documents from `specs/4181-mg-4181-gate-serial-tests-shorter/`

**Prerequisites**: plan.md, spec.md, research.md, quickstart.md

**Tests**: no new test; the changed tests prove themselves in the proof runs.

## Phase 1: Setup

- [x] T001 List the 70 serial tests of the gate of fb5dd0b012 with their times in specs/4181-mg-4181-gate-serial-tests-shorter/evidence/serial-tests.tsv

## Phase 2: Foundational

No task: no shared part is needed.

## Phase 3: User Story 1 - Tests whose reason has gone (Priority: P1) 🎯 MVP

**Goal**: three long tests run beside others. **Independent test**: quickstart step 2 with only these three as the judged tests.

- [x] T002 [P] [US1] Take RUN_SERIAL off core.experiment_receipts, keep its lock and rewrite the comment in tests/cli/CMakeLists.txt
- [x] T003 [P] [US1] Take RUN_SERIAL off evidence.r7_run_entry and evidence.r6_fz01_freeze_tools and rewrite both comments in tests/evidence/CMakeLists.txt

## Phase 4: User Story 2 - Crash and storage tests that share nothing (Priority: P2)

**Goal**: twelve tests run beside others. **Independent test**: quickstart step 2, and the fault tally passes.

- [x] T004 [P] [US2] Take RUN_SERIAL off the five crash tests, with the reason, in tests/fault_injection.cmake
- [x] T005 [P] [US2] Take RUN_SERIAL off test_fault_disk_access and test_fault_edit_race, with the reason, in tests/fault_storage.cmake
- [x] T006 [P] [US2] Take RUN_SERIAL off test_workspace_powerloss, test_workspace_migration and test_workspace_persistence_e2e, with the reason, in tests/workspace_saving.cmake
- [x] T007 [P] [US2] Take RUN_SERIAL off backlog.r8_172.ac01 and backlog.r8_173.ac01, with the reason, in tests/qt/CMakeLists.txt

## Phase 5: User Story 3 - Everyone can see why a test runs alone (Priority: P3)

**Goal**: one list with reasons. **Independent test**: the list names the same 70 tests as the gate's listing.

- [x] T008 [US3] Write reason and decision for all 70 tests in specs/4181-mg-4181-gate-serial-tests-shorter/evidence/serial-tests.tsv

## Phase 6: Polish and proof

- [x] T009 Compare settings and test sources before and after: only RUN_SERIAL differs, on exactly the 15 tests; write it in specs/4181-mg-4181-gate-serial-tests-shorter/evidence/proof.md
- [ ] T010 Proof runs in the slot the lead names (quickstart steps 1 to 3); put back any test that fails; write the results in specs/4181-mg-4181-gate-serial-tests-shorter/evidence/proof.md
- [ ] T011 Hand the branch to the lead for the next batch; update specs/4181-mg-4181-gate-serial-tests-shorter/evidence/serial-tests.tsv if a test went back

After the gate, not a task of this branch: the minutes of the serial part and any rerun, in amendments/001.md (SC-004, SC-005).

## Dependencies and order

T002 to T007 are independent (different files). T009 needs all of them, T010 needs T009, T011 needs T010.

## Implementation strategy

Story 1 alone gives 202 s of the 329 s. Both stories go into one proof run, because a fresh configure and build is needed once.

## Phase 7: Convergence

- [ ] T012 Run the five proof runs beside the neighbours with reruns off (quickstart steps 1-3) and put back any test that fails, per FR-008 and SC-003 (missing)
- [ ] T013 Prove evidence.r7_run_entry and evidence.r6_fz01_freeze_tools in parallel where they actually run (CI full suite or the proof runs), since the gate leaves out the `full` label, per FR-002 and SC-005 (partial)
- [ ] T014 Report the serial part of two gates with the change against the 15 tests' own times in amendments/001.md, per SC-004 and SC-005 (missing)
- [ ] T015 Compare CTest's own listing before and after (only RUN_SERIAL on the 15 tests differs) and add it to evidence/proof.md, per FR-007 and SC-002 (partial)
