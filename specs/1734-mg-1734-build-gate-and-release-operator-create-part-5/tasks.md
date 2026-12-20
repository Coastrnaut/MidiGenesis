# Tasks: Packaged studio and CLI start smoke (MG-1734)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/packaged-start-smoke.md
**Tests**: the feature is a test (CTest `backlog.cap_0270.ac05_packaged_start_smoke`).

## Phase 1: Setup

- [X] T001 Add optional `MG_STANDIN_FAIL_CODE` (decimal, default 3) used for the program named by `MG_STANDIN_FAIL` in tests/repo_check/drivers/package_standin.cpp; default behaviour unchanged

## Phase 2: Foundational

- [X] T002 Create the driver skeleton tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake (first line `cmake_minimum_required(VERSION 3.25)`; required MG_ROOT, MG_TOOL, MG_STANDIN, MG_WORK; problem() collector; plant the synthetic package from tests/repo_check/r6-281/package-files.txt plus the attribution page via cmake/qt_attribution.cmake; copy the stand-in over every program of the GUI-included launch plan)

## Phase 3: User Story 1 - launch plan covers the CLI and the studio (P1)

- [X] T003 [US1] In the driver, require plan lines `0\tmidigenesis.exe\t--version` and `0\tmidigenesis_studio.exe\t--smoke-test` with the GUI included, and the studio line absent with `--no-gui` (FR-001)

## Phase 4: User Story 2 - start from the zip, no Qt build tools reachable (P1)

- [X] T004 [US2] In the driver, zip the package (one top-level folder), set QT_PLUGIN_PATH, QT_QPA_PLATFORM and CMAKE_PREFIX_PATH in the environment, run cmake/check_package.cmake with MG_PKG_ZIP and MG_PKG_LAUNCH=ON (GUI included) and require exit 0, report `gui_launch_skipped: false` and exit codes 0 (FR-002)
- [X] T005 [US2] In the driver, read the stand-in start log and require exactly one `midigenesis --version` and one `midigenesis_studio --smoke-test` start, each with a 3-entry PATH led by the package bin folder (FR-003)

## Phase 5: User Story 3 - a loader error fails the check (P1)

- [X] T006 [US3] In the driver, plant MG_STANDIN_FAIL=midigenesis_studio with MG_STANDIN_FAIL_CODE=3221225781 and require exit 1 and a FAIL line naming `midigenesis_studio.exe --smoke-test exited 3221225781`; plant MG_STANDIN_FAIL=midigenesis (code 3) and require a FAIL line naming `midigenesis.exe --version` (FR-004); end with FATAL_ERROR on problems, else `packaged start smoke: OK`

## Phase 6: Polish and registration

- [X] T007 Register CTest backlog.cap_0270.ac05_packaged_start_smoke in tests/repo_check/batches/r6-281.cmake (PASS_REGULAR_EXPRESSION "packaged start smoke: OK", TIMEOUT 300) and add it to the Windows-only entry in tests/windows_only.cmake with its reason
- [X] T008 [P] Add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv and a reviewed entry for `cap0270-packaged-start-smoke.cmake` in tests/r6/end_user_paths/honesty-reasons.json
- [ ] T009 Reconfigure, build mg_repo_check and mg_package_standin, run the new test, governance.r6_install_without_python, governance.r6_test_honesty and core/governance gate_core_step checks; record results

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 (one driver file; T008 can run beside T007).

## Implementation Strategy

MVP is US1 (plan coverage); US2 and US3 complete AC-5 and the ledger's fail clause. All in one driver, one commit per logical unit.

## Phase 7: Convergence

- [ ] T010 Run the planted-failure package checks in tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake with WORKING_DIRECTORY set to MG_WORK, so their temporary launch-results file stays in the work folder, per spec Edge Cases (partial)
