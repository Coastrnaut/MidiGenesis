# Tasks: Window tests no longer wait for each other

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

The boxes are ticked only from a reviewer's written report or a test log, with the source named.

## Phase 1: Setup

- [ ] T001 List every test that held the lock in gate 7 or on main at cbf88a195b with program, time, decision and reason in evidence/tests.tsv, and the changed names in evidence/changed-tests.txt (FR-001, SC-001)

## Phase 2: User Story 1 - The gate ends sooner (P1)

**Independent test**: the listing before and after differs only in the lock.

- [ ] T002 [US1] Remove RESOURCE_LOCK qt-offscreen in tests/qt/CMakeLists.txt, tests/private_marks.cmake, tests/shell.cmake and tests/fluidsynth/CMakeLists.txt from the tests of FR-002
- [ ] T003 [US1] Keep the lock on the tests of FR-003 with the reason beside each registration in tests/qt/CMakeLists.txt, tests/gui/window_user_flows.cmake, tests/gui/studio_own_profile.cmake and tests/repo_check/batches/r6-282.cmake, and correct the comment in tests/performance.cmake

## Phase 3: User Story 3 - The lock doesn't come back by copying (P2)

**Independent test**: a lock added to one window test is refused by name and file.

- [ ] T004 [US3] Extend tests/governance/repo_structure/serial_locks_b.cmake with the short list, the reading of the registration files, the refusal when nothing was read and the planted case (FR-005)

## Phase 4: User Story 2 - The results stay trustworthy (P1), in a slot

**Independent test**: five of five runs beside other tests.

- [ ] T005 [US2] Compare all test properties before and after (quickstart step 1); keep the result in evidence/proof.md (FR-004, SC-002)
- [ ] T006 [US2] Run governance.r8_serial_locks_b (quickstart step 2); add the log line to evidence/proof.md (FR-005)
- [ ] T007 [US2] Run the changed tests five times beside other tests (quickstart step 3); keep totals, time and every failure in evidence/proof.md (FR-006, SC-003)
- [ ] T008 [US2] For each test that failed: lock back in its registration, name in the short list of tests/governance/repo_structure/serial_locks_b.cmake, failure as the reason in evidence/tests.tsv; run steps 2 and 3 again for it. With no failure, say so in evidence/proof.md (FR-006)

## Phase 5: Join and measure

- [ ] T009 Renew tests/test-audit.tsv when the branch joins, in the joiner's lists commit
- [ ] T010 From the first gate, write the time of the waiting window tests and the whole test time beside gate 7's in evidence/proof.md (SC-004)
- [ ] T011 From the first two gates, write in evidence/proof.md whether a changed test failed or passed only on the rerun (SC-005)

## Dependencies

T001 before T002 to T004. T002 to T004 before T005 to T007. T008 after T007. T009 at the join. T010 and T011 after the gates.
Nothing runs in parallel in the slot except the load runs of T007. The smallest useful part is T001 to T008.
