# Tasks: MG-1199 temp_leak first-run per-test check

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/temp-leak-check.md, quickstart.md
**Tests**: the self-test `governance.temp_leak_selftest` (FR-009) is written before the check change and must fail
against the old check's first-run blind spot.
**Start condition**: MG-1197 has landed on the slot's base (pipelined Spec Kit: implement waits for it). Builds through
the build token, tests through the test pool, `-j 8` below-normal; stop only processes you started (own recorded PIDs).

## Phase 1: Setup

- [ ] T001 Merge the current base (with MG-1197) into the slot branch and record the old check's per-subject verdicts
  and its run time (`ctest -R "^governance\.temp_leak$"`) in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/old-new-verdicts.txt ("old" column)
- [ ] T002 Confirm R1: run two subjects plus a probe at `-j 24` and save the LastTest.log block format and path
  (including under `ctest --preset ... --output-junit`) to specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/lasttest-format.txt

## Phase 2: Foundational

- [ ] T003 In tests/governance/CMakeLists.txt, remove research.r6_e51 from `_mg_temp_leak_tests` (17 names, FR-007
  list verbatim) and add `_mg_temp_leak_extended_tests` = research.r6_e51
- [ ] T004 In the deferred `_mg_temp_leak_lock_dir` pass of tests/governance/CMakeLists.txt, append to each subject
  ENVIRONMENT `TEMP`, `TMP`, `TMPDIR` = `${CMAKE_BINARY_DIR}/test-temp/<name>` unless it already sets TEMP (then record
  its folder), FIXTURES_REQUIRED `mg_test_temp`, and create the folder at configure time; keep `temp_leak_<name>` locks
  and the copied fixtures (FR-001, FR-002, FR-011)

## Phase 3: User Story 2 - A planted leak still fails (P1, test first)

**Independent test**: `ctest -R "^governance\.temp_leak_selftest$"` passes; its log shows FAIL for `leak.txt` and
`held.txt` and OK for the clean subject.

- [ ] T005 [US2] Write tests/governance/temp_leak_selftest.cmake: scratch build folder with a fake LastTest.log naming
  three planted subjects and their roots; case 1 writes `leak.txt`; case 2 starts a child holding `held.txt` open
  (Windows `powershell Start-Process -PassThru`, else `sh -c '... & echo $!'`), records its PID, and stops only that PID
  after the check; case 3 is clean; expects the contract's output lines; prints `temp_leak_selftest: OK`
- [ ] T006 [US2] Register `governance.temp_leak_selftest` (LABELS governance, pass `temp_leak_selftest: OK`,
  TIMEOUT 300) in tests/governance/CMakeLists.txt; run it against the unchanged check and record that it fails (the old
  check has no first-run mode) in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/selftest.log

## Phase 4: User Story 1 - No second run of the subjects (P1)

**Independent test**: default-tier run of the 17 subjects plus the check: `first-run 17, re-run 0`, OK, under 30 s.

- [ ] T007 [US1] In tests/governance/temp_leak.cmake add the first-run path: read
  `${BUILD}/Testing/Temporary/LastTest.log`, mark each subject ran/passed/failed, list each ran-and-passed subject's
  root (minus the mg_ledger cache file), "cannot judge" for ran-and-failed, old re-run path unchanged for the rest
  (FR-003..FR-006, FR-012)
- [ ] T008 [US1] In tests/governance/temp_leak.cmake write `${BUILD}/temp_leak/leftovers.txt` (subject, relative path,
  size, time) before exiting, keep the files, print `temp_leak: <n> tests; first-run <a>, re-run <b>; leftovers <c>`
  (contract output lines)
- [ ] T009 [US1] Give governance.temp_leak DEPENDS on the 17 subjects in tests/governance/CMakeLists.txt (no
  FIXTURES_CLEANUP; research R2); keep TIMEOUT 1800, pass `temp_leak: OK`, labels and locks
- [ ] T010 [US1] Reconfigure, build, rerun T006's self-test (now passes) and the 17 subjects plus the check at `-j 24`;
  fill the "new" column of evidence/old-new-verdicts.txt (old = new for all 17, FR-010)

## Phase 5: User Story 3 - Filtered runs still judge every subject (P2)

**Independent test**: `ctest -R "^governance\.temp_leak$"` alone prints `first-run 0, re-run 17` and passes.

- [ ] T011 [US3] Run the check alone and a 10-subject subset with the check; record both summaries in
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/filtered-runs.txt; run one subject alone and confirm
  the check is not started
- [ ] T012 [US3] Rename or remove LastTest.log before a check-only run (planted unreadable log) and record that every
  subject is re-run (no vacuous pass) in evidence/filtered-runs.txt

## Phase 6: User Story 4 - research.r6_e51 in the extended tier (P2)

**Independent test**: extended preset run of research.r6_e51 and `governance.temp_leak_extended` passes, first-run 1.

- [ ] T013 [US4] Register `governance.temp_leak_extended` in tests/governance/CMakeLists.txt (same script,
  `-DTESTS=^research\.r6_e51$`, LABELS governance, DEPENDS research.r6_e51, FIXTURES_REQUIRED r7_oracle_runner,
  RESOURCE_LOCK temp_leak_research.r6_e51) and `mg_tier_entry(governance.temp_leak_extended TIER extended DISPOSITION MG-1199)`
  in tests/tiers.cmake
- [ ] T014 [US4] Write the OD-R8-15 audit row for governance.temp_leak_extended (FR-008 wording) to
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/od-r8-15-rows.md; run the extended preset for
  `r6_e51|temp_leak_extended` and list the default tier (`--show-only=json-v1`) to show both are absent there

## Phase 7: Polish & Cross-Cutting

- [ ] T015 Update the header comment of tests/governance/temp_leak.cmake and the C11/C31/C49 block comment in
  tests/governance/CMakeLists.txt to describe the first-run check and MG-1199
- [ ] T016 Run `ctest --preset agent-ninja-release -R "^(governance|docs)\.|^build\.tier" -j 8` through the test pool;
  record in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/targeted-tests.txt
- [ ] T017 After the next two gates, copy governance.temp_leak's times from the manifests into
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/timing.md (SC-001, measured only)

## Dependencies

- T001-T002 → T003-T004 → US2 (T005-T006) → US1 (T007-T010) → US3 (T011-T012); US4 (T013-T014) after T003, parallel
  to US1. Polish last; T017 after two gates.

## Parallel opportunities

- No [P] tasks: every story edits tests/governance/CMakeLists.txt or temp_leak.cmake; US4 may be done beside US1 on separate commits.
- T011 and T014 runs are independent once T010 passes.

## Implementation strategy

MVP = Phases 1-4 (the gate saving with the planted proof). US3 and US4 follow in the same branch before the merge.
