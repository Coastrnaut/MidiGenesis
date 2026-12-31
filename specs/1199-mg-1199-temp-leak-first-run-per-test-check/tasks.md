# Tasks: MG-1199 temp_leak first-run per-test check

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/temp-leak-check.md, quickstart.md
**Tests**: the self-test `governance.temp_leak_selftest` (FR-009) is written before the check change and must fail
against the old check's first-run blind spot.
**Start condition**: MG-1197 has landed on the slot's base (pipelined Spec Kit: implement waits for it). Builds through
the build token, tests through the test pool, `-j 8` below-normal; stop only processes you started (own recorded PIDs).

## Phase 1: Setup

- [X] T001 Merge the current base (with MG-1197) into the slot branch and record the old check's per-subject verdicts
  and its run time (`ctest -R "^governance\.temp_leak$"`) in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/old-new-verdicts.txt ("old" column)
- [X] T002 Decide the stamp runner form (research R1): check the minimum CMake on the Windows, Linux and macOS CI hosts
  for `cmake_language(EXIT)`; record the choice (CMake script or tiny C++ launcher) in
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/stamp-runner.md

## Phase 2: Foundational

- [X] T003 Add the stamp runner (tests/cmake/mg_test_stamp_run.cmake or the launcher) and `mg_test_stamp_wrap(<test>)`
  to tests/cmake/MidiGenesisParamTests.cmake (writes `<build>/temp-leak/<test>.ran`: run_id, start_utc, end_utc, exit, pass — the registered pass
  expression applied to the passed-through output, or exit 0 when there is none;
  output and exact exit code passed through), and make `MODE=reset` in tests/governance/r8/test_families.cmake write
  `<build>/temp-leak/invocation.start`; tell MG-1034's owner (its files)
- [X] T004 In tests/governance/CMakeLists.txt, remove research.r6_e51 from `_mg_temp_leak_tests` (17 names, FR-007
  list verbatim) and add `_mg_temp_leak_extended_tests` = research.r6_e51
- [X] T005 In the deferred `_mg_temp_leak_lock_dir` pass of tests/governance/CMakeLists.txt, append to each subject
  ENVIRONMENT `TEMP`, `TMP`, `TMPDIR` = `${CMAKE_BINARY_DIR}/test-temp/<name>` unless it already sets TEMP (then record
  its folder), FIXTURES_REQUIRED `mg_test_temp`, wrap its command with `mg_test_stamp_wrap`, and create the folder at
  configure time; keep `temp_leak_<name>` locks
  and the copied fixtures (FR-001, FR-002, FR-011)

## Phase 3: User Story 2 - A planted leak still fails (P1, test first)

**Independent test**: `ctest -R "^governance\.temp_leak_selftest$"` passes; its log shows FAIL for `leak.txt` and
`held.txt` and OK for the clean subject.

- [X] T006 [US2] Write tests/governance/temp_leak_selftest.cmake: scratch build folder with an `invocation.start`
  marker, complete `.ran` stamps for three planted subjects and their roots, and one stale stamp (older than the
  marker) whose subject must be re-run; case 1 writes `leak.txt`; case 2 starts a child holding `held.txt` open
  (Windows `powershell Start-Process -PassThru`, else `sh -c '... & echo $!'`), records its PID, and stops only that PID
  after the check; case 3 is clean; expects the contract's output lines; prints `temp_leak_selftest: OK`
- [X] T007 [US2] Register `governance.temp_leak_selftest` (LABELS governance, pass `temp_leak_selftest: OK`,
  TIMEOUT 300) in tests/governance/CMakeLists.txt; run it against the unchanged check and record that it fails (the old
  check has no first-run mode) in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/selftest.log

## Phase 4: User Story 1 - No second run of the subjects (P1)

**Independent test**: default-tier run of the 17 subjects plus the check: `first-run 17, re-run 0`, OK, under 30 s.

- [X] T008 [US1] In tests/governance/temp_leak.cmake add the first-run path: read `${BUILD}/temp-leak/invocation.start`
  and each `<subject>.ran`; a complete stamp newer than the marker marks it ran, its `pass` field passed/failed; list each ran-and-passed subject's
  root (minus the mg_ledger cache file), "cannot judge" for ran-and-failed, old re-run path unchanged for the rest
  (FR-003..FR-006, FR-012)
- [X] T009 [US1] In tests/governance/temp_leak.cmake write `${BUILD}/temp_leak/leftovers.txt` (subject, relative path,
  size, time) before exiting, keep the files, print `temp_leak: <n> tests; first-run <a>, re-run <b>; leftovers <c>`
  (contract output lines)
- [X] T010 [US1] Give governance.temp_leak DEPENDS on the 17 subjects in tests/governance/CMakeLists.txt (no
  FIXTURES_CLEANUP; research R2); keep TIMEOUT 1800, pass `temp_leak: OK`, labels and locks
- [X] T011 [US1] Reconfigure, build, rerun T007's self-test (now passes) and the 17 subjects plus the check at `-j 24`;
  fill the "new" column of evidence/old-new-verdicts.txt (old = new for all 17, FR-010)

## Phase 5: User Story 3 - Filtered runs still judge every subject (P2)

**Independent test**: `ctest -R "^governance\.temp_leak$"` alone prints `first-run 0, re-run 17` and passes.

- [X] T012 [US3] Run the check alone and a 10-subject subset with the check; record both summaries in
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/filtered-runs.txt; run one subject alone and confirm
  the check is not started
- [X] T013 [US3] Plant stale stamps (touch every `.ran` to before `invocation.start`) and an incomplete stamp, run the
  check, and record that those subjects are re-run (no vacuous pass) in evidence/filtered-runs.txt; run one subject
  with `--repeat until-pass:2` (planted first-attempt failure) and record that the stamp holds the last attempt

## Phase 6: User Story 4 - research.r6_e51 in the extended tier (P2)

**Independent test**: extended preset run of research.r6_e51 and `governance.temp_leak_extended` passes, first-run 1.

- [X] T014 [US4] Register `governance.temp_leak_extended` in tests/governance/CMakeLists.txt (same script,
  `-DTESTS=^research\.r6_e51$`, LABELS governance, DEPENDS research.r6_e51, FIXTURES_REQUIRED r7_oracle_runner,
  RESOURCE_LOCK temp_leak_research.r6_e51) and `mg_tier_entry(governance.temp_leak_extended TIER extended DISPOSITION MG-1199)`
  in tests/tiers.cmake
- [X] T015 [US4] Write the OD-R8-15 audit row for governance.temp_leak_extended (FR-008 wording) to
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/od-r8-15-rows.md; run the extended preset for
  `r6_e51|temp_leak_extended` and list the default tier (`--show-only=json-v1`) to show both are absent there

## Phase 7: Polish & Cross-Cutting

- [X] T016 Update the header comment of tests/governance/temp_leak.cmake and the C11/C31/C49 block comment in
  tests/governance/CMakeLists.txt to describe the first-run check and MG-1199
- [ ] T017 Run `ctest --preset agent-ninja-release -R "^(governance|docs)\.|^build\.tier" -j 8` through the test pool;
  record in specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/targeted-tests.txt
- [ ] T018 After the next two gates, copy governance.temp_leak's times from the manifests into
  specs/1199-mg-1199-temp-leak-first-run-per-test-check/evidence/timing.md (SC-001, measured only)

## Dependencies

- T001-T002 → T003-T005 → US2 (T006-T007) → US1 (T008-T011) → US3 (T012-T013); US4 (T014-T015) after T004, parallel
  to US1. Polish last; T018 after two gates.

## Parallel opportunities

- No [P] tasks: every story edits tests/governance/CMakeLists.txt or temp_leak.cmake; US4 may be done beside US1 on separate commits.
- T012 and T015 runs are independent once T011 passes.

## Implementation strategy

MVP = Phases 1-4 (the gate saving with the planted proof). US3 and US4 follow in the same branch before the merge.

## Phase 8: Convergence

- [x] T019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: amendment 002, 2; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.temp_leak_selftest no. 3529 Passed) Bring governance.temp_leak and governance.temp_leak_selftest into the gate (drop them from MG_GATE_FULL_GOVERNANCE in tests/gate_scope.cmake, or record an amendment that they are full-tier) per FR-003, FR-005, FR-009, SC-002 (partial)
- [ ] T020 Reconcile the default subject list (13 in tests/cmake/MidiGenesisParamTests.cmake:70) with FR-007/SC-004 (17) through an amendment naming the removed and added subjects per FR-007 (contradicts)
- [x] T021 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: temp_leak_selftest.cmake:126-129; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3529 Passed) Add a self-test case where a subject ran in this invocation and failed, asserting the "cannot judge" message per FR-006 (missing)
- [ ] T022 Record the per-test root naming (test-temp/lNN instead of test-temp/<subject name>) and the AUDIT-02380 DISPOSITION in an amendment per FR-001, FR-008 (contradicts)

## Gate 4c review (2026-12-25)

- T017-T022 stay open: governance.temp_leak tests are not in the gate's product scope, the subject list and root naming contradict FR-007/FR-001 pending amendments, the FR-006 self-test case is missing; T018 needs two later gate manifests. Checklist second look not done while these tasks are open.
