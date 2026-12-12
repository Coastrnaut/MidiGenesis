# Tasks: MG-1142 DAW report checks report not_run without evidence

**Input**: specs/1142-mg-1142-daw-reaper-reports-not-run/ (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: requested (FR-007, FR-008).

## Phase 1: Setup

- [x] T001 Confirm the OK-without-evidence paths in tools/repo_check/checks/daw_reports.cpp (reaperMain, liveMain, liveRun pending) and the FATAL_ERROR in cmake/RepoCheckDriver.cmake

## Phase 2: Foundational (driver and registration, US3 prerequisites)

- [x] T002 cmake/RepoCheckDriver.cmake: when the check exits 77, `cmake_language(EXIT 77)` on CMake >= 3.29, else FATAL_ERROR naming exit 77; any other non-zero exit fails as before
- [x] T003 cmake/MidiGenesisRepoCheck.cmake: optional `SKIP_RETURN_CODE <n>` argument that sets the CTest SKIP_RETURN_CODE property (header comment updated)

## Phase 3: User Story 1 - missing evidence is a skip (P1)

- [x] T004 [US1] tools/repo_check/checks/daw_reports.cpp reaperMain: missing root prints `daw_reaper_reports: NOT RUN (local evidence not available: <arg>; not in git)` and returns 77
- [x] T005 [US1] liveMain: missing root prints `daw_ableton_reports: NOT RUN (local evidence not available: <arg>; not in git)`, 77; liveRun reports pending to its caller; root with no compared run and no failure prints `daw_ableton_reports: NOT RUN (no Live run has reports: <arg>)`, 77; a single pending run directory gives the same
- [x] T006 [US1] tests/repo_check/batches/r6-280.cmake: both DAW registrations add `SKIP_RETURN_CODE 77` and keep their pass expression

## Phase 4: User Story 2 - evidence keeps today's verdicts (P1)

- [x] T007 [US2] Self-tests in daw_reports.cpp: reaper `missing-root` (exit 77, NOT RUN, no OK); live `missing-root`, `pending` (root: 77, NOT RUN, no OK), `pending-single` (77), `pending-beside-compared` (OK, 0); every other case unchanged

## Phase 5: User Story 3 - the skip reaches CTest (P1)

- [x] T008 [US3] tests/repo_check/skip/repo_check_skip.cmake: (a) hand-written CTestTestfile with three driver runs of mg_repo_check (missing REAPER root -> Not Run, empty root -> Failed, `self-test` -> Passed) and SKIP_RETURN_CODE 77, run with `ctest --test-dir`; (b) `ctest --show-only=json-v1` of the build: both DAW tests carry SKIP_RETURN_CODE 77 and a pass expression; a planted listing without it is rejected; (c) only when `.autonomy/evidence/MG-104`/`MG-295` are absent: `ctest -R` of each DAW test reports Not Run; prints `repo_check_skip: OK`
- [x] T009 [US3] tests/repo_check/batches/mg-1142.cmake: register `governance.repo_check_skip` (LABELS governance, exit code with FAIL "FAIL: ", no pass pattern (governance.r6_test_honesty); the script prints `repo_check_skip: OK` on success)

## Phase 6: Polish

- [x] T010 Re-run `cmake --preset windows-msvc-ninja`, build, run the quickstart tests and governance.test_audit_complete / tier checks for the new test; update tests/test-audit.tsv and tiers if the governance checks ask for the new test
