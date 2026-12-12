# Tasks: Paid program split into mg_real_run

**Input**: specs/1081-mg-1081-paid-program-split/ (spec, plan, research, data-model, contracts/cli.md, quickstart)
**Tests**: requested (SC-001..005, FR-008); all configure-time or mock, never against a provider.

## Phase 1: Setup

- [x] T001 Record base outputs for parity (SC-004): with the branch-base build, capture stdout and exit code of `mg_qt_tests real_validation` (no args) and `spend-total --key-ring-ledger <temp file created by this step; never run without the flag>` into tests/fixtures/mg1081/usage.txt and tests/fixtures/mg1081/spend_total.txt (mock ledger only, never a real ledger)

## Phase 2: Foundational

- [x] T002 Add `option(MIDIGENESIS_BUILD_REAL_RUN "Build the paid-run client mg_real_run (never a test)" ON)` next to the MG-1013 options in CMakeLists.txt (FR-004)

## Phase 3: User Story 1 - The paid program is its own executable (P1)

**Independent test**: `mg_qt_tests real_validation` refused; `mg_real_run` usage and spend-total equal the fixtures.

- [x] T003 [US1] Replace `mg_test_program(mg_qt_tests real_validation tools/real_validation_main.cpp)` with `if(MIDIGENESIS_BUILD_REAL_RUN) add_executable(mg_real_run tools/real_validation_main.cpp)` linked to `mg_real_validation`, `mg_apply_flags`, AUTOMOC off, runtime output beside the runners, in tests/qt/CMakeLists.txt (FR-001, FR-002, FR-003)
- [x] T004 [US1] Turn `MG_TEST_MAIN_ARGS(real_validation, ...)` into a plain `main` keeping the test main's process set-up (error mode, crash handling) in tests/tools/real_validation_main.cpp (FR-001)
- [x] T005 [US1] New CMake script test `build.real_run_split` in tests/cmake/real_run_split_test.cmake registered in tests/cmake/CMakeLists.txt (or the file that registers `cmake.*` script tests): configure-time facts only, never starting `mg_real_run`: runner program lists contain no `real_validation` (SC-001); the `mg_real_run` target exists when the option is ON; no `install(TARGETS mg_real_run` in cmake/MidiGenesisInstall.cmake (FR-006)

## Phase 4: User Story 2 - No test can start the paid program (P1)

**Independent test**: planted registrations refused; real tree passes.

- [x] T006 [US2] Refuse a test whose resolved command executable base name is `mg_real_run` or `mg_real_run.exe` with reason "paid program" in cmake/tier_manifest.cmake (FR-005)
- [x] T007 [US2] Planted cases (name, `$<TARGET_FILE:mg_real_run>`, `real_validation` argument) in tests/cmake/tiers_test.cmake (SC-002)
- [x] T008 [US2] Runner guard: refuse a program named `real_validation` in any runner in tests/cmake/MidiGenesisTestRunners.cmake `mg_finalize_test_runners()` (SC-001)

## Phase 5: User Story 3 - The paid program can be left out (P2)

- [x] T009 [US3] Configure check with `-DMIDIGENESIS_BUILD_REAL_RUN=OFF` (fresh temp build dir, configure only) asserting no `mg_real_run` target and the mock tests still configured, in tests/cmake/real_run_split_test.cmake (SC-003)

## Phase 6: User Story 4 - References follow the move (P2)

- [x] T010 [P] [US4] Freeze tool list `mg_qt_tests` -> `mg_real_run` and its comment in scripts/experiments/evidence.py (FR-007)
- [x] T011 [P] [US4] Add `mg_real_run` to `kExes` in tools/repo_check/checks/lab_bin.cpp (FR-007)
- [x] T012 [P] [US4] F1 expectations name `mg_real_run` in tests/evidence/freeze_tools/freeze_tools.cmake (FR-007)
- [x] T013 [US4] Update operator runbooks under docs/lab/engineering/rounds/round6/operator/ that name the client (none today: confirm with git grep and record); historical records untouched (SC-005)

## Phase 7: Polish

- [x] T014 Parity by hand (SC-004, not a CTest): run `mg_real_run` with no args and `spend-total --key-ring-ledger <temp mock>`, compare to tests/fixtures/mg1081/; then reconfigure, build through the token, run targeted tests (feature tests, `^(governance|docs)\.`, cmake/tiers, freeze_tools, repo_check, test_real_song_production) and record results in specs/1081-mg-1081-paid-program-split/quickstart.md notes

## Dependencies

T001 before T003. T002 before T003/T009. US1 before US2 (T006 needs the target name) and US3. US4 tasks are independent [P].

## Parallel examples

T010, T011, T012 touch different files.

## Implementation strategy

MVP: US1 + US2 (the paid program leaves the test runner and cannot come back). Then US3 and US4.

## Progress notes (2026-12-10, agent)

- T001: tests/fixtures/mg1081/usage.txt and spend_total.txt captured from the branch-base build (`mg_qt_tests
  real_validation` with no arguments, and `spend-total --key-ring-ledger <temporary missing file>`; read only, no
  provider, no real ledger).
- T003/T004: `mg_real_run` (plain `main` with the runners' `prepareHeadlessStart`) inside `if(MIDIGENESIS_BUILD_REAL_RUN)`;
  `mg_qt_tests` no longer holds `real_validation`.
- T005/T009: `build.real_run_split` (tests/cmake/real_run_split_test.cmake, registered in tests/build.cmake) checks the
  source facts (no registration, guarded definition, one definition, runner guard, no install rule, tier refusal) and the
  build under test (target present exactly when the cached option is ON; mock tests configured). The OFF configure of a
  fresh tree is a by-hand step (quickstart), not a CTest: a full fresh configure with Qt is too heavy for a gate test.
- T006/T007: `cmake/tier_manifest.cmake` refuses a test whose command executable is `mg_real_run(.exe)` ("paid
  program"); planted T8/T9 in tests/cmake/tiers_test.cmake (with T7, 3 of 3 planted registrations, SC-002).
- T008: `mg_finalize_test_runners()` refuses a program named `real_validation` or `mg_real_run`.
- T010-T012: evidence.py FREEZE_TOOLS, lab_bin kExes (+ the governance.lab_bin_drop driver's fake executables) and the
  freeze_tools F1 expectations name `mg_real_run`. Lead decision 2026-12-10: the frozen runbooks and historical records
  are unchanged.
- T013: `git grep "mg_qt_tests real_validation"` finds no current runbook line (docs/lab/engineering/rounds/round6/operator
  has none); the only hit is the Round 8 master plan, a planning record, left unchanged.

## Phase 8: Convergence

- [x] T015 Record the FR-009 evidence in specs/1081-mg-1081-paid-program-split/quickstart.md: list the files changed by the MG-1081 commits and the programs whose sources they feed; product programs (midigenesis, midigenesis_ws, midigenesis_mcp, studio, mg_evidence) unchanged; mg_repo_check changes only by the FR-007 lab_bin list (a reference that FR-007 requires, so it is the one stated exception besides mg_qt_tests and mg_real_run) per FR-009 (partial)
