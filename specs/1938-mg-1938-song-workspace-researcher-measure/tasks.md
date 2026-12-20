# Tasks: Locality and fault recovery counts (MG-1938)

**Input**: spec.md, plan.md, contracts/measures.md
**Tests**: requested by the acceptance (two CTest names).

## Phase 1: User Story 1 - locality count (P1)

- [x] T001 [US1] Declare `LocalityCount` and `measureLocality(base, result, scopes)` plus `localityReportLine` in
  include/midigenesis/orchestration/locality.h (Qt-free; scopes are IngestScope)
- [x] T002 [US1] Implement them in src/orchestration/locality.cpp per contracts/measures.md (stable ids, 1-based start bar,
  covered rule, changed rule, at most 20 examples, secondary label)
- [x] T003 [US1] tests/workspace/locality/locality_check.cpp: a person's edit of one note (scope its track and bar), a
  batch of two parallel jobs (bass and lead, bars 1-2), a batch of one job (keys, bars 3-4) all 0 of N with N above 0;
  planted: one note changed outside every scope gives exactly 1 and names it; edge cases (moved across the boundary
  counts inside, added and removed outside count, empty track list, whole song gives 0 of 0)
- [x] T004 [US1] Register `backlog.cap_0392.ac01_locality_count` in tests/workspace/CMakeLists.txt

## Phase 2: User Story 2 - fault recovery tally (P2)

- [ ] T005 [US2] tests/fault/fault_harness.h: count every helper run that reached its fault point (runToReady and the
  self-terminating run); `faultTallyCheckEnd(failed)` books a check's faults; `faultTallyWrite(fixture)` writes
  `<fixture> injected=I recovered=R` to the record folder compiled in as MG_FAULT_TALLY_DIR
- [ ] T006 [US2] In each of tests/fault/test_crash_before_dispatch.cpp, test_crash_after_dispatch.cpp,
  test_crash_after_candidate.cpp, test_crash_during_approval.cpp and test_crash_during_manual_edit.cpp: a `cleanup()`
  slot booking the check with QTest::currentTestFailed() and a `cleanupTestCase()` (or the existing one) writing the
  record; no existing check changed
- [ ] T007 [US2] tests/fault/fault_tally.cmake: read the five records, print per fixture and the total with the label,
  fail on a missing record, injected 0 or recovered below injected
- [ ] T008 [US2] tests/fault_injection.cmake: MG_FAULT_TALLY_DIR on the five fixtures, a clean step
  (FIXTURES_SETUP fault_tally_clean), the five fixtures FIXTURES_SETUP fault_tally and FIXTURES_REQUIRED
  fault_tally_clean, and `backlog.cap_0392.ac01_fault_recovery_tally` FIXTURES_REQUIRED fault_tally

## Phase 3: Build and run

- [ ] T009 Reconfigure, build mg_core_tests, mg_qt_tests and mg_studio_tests, run both CTest names (Qt offscreen)

## Dependencies

T001 -> T002 -> T003 -> T004; T005 -> T006 -> T008; T007 -> T008; T009 last. US1 and US2 are independent. MVP: US1.
