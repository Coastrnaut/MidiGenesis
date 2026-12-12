# Quickstart: MG-1081 validation

Reconfigure (`cmake --preset windows-msvc-ninja` through msvc_env), build through the token, then test with
`-R "^^(cmake\.tiers^|build\.real_run_split^|test_real_validation_connect^|test_real_song_production)"`.
Expected: planted paid-program tests refused, runner lists without `real_validation`, `mg_real_run` usage parity.
Never start `mg_real_run` against a provider.

## Notes (2026-12-10, slot-5 agent)

- T009 (by hand, SC-003): `cmake --preset windows-msvc-ninja -B build/r8-off -DMIDIGENESIS_BUILD_REAL_RUN=OFF` (through
  msvc_env, configure only) exited 0; `build.ninja` holds no `mg_real_run` edge, still builds the `mg_real_validation`
  library, and the CTest file registers `test_real_validation_connect` and `test_real_song_production`. The temporary
  build folder was removed afterwards.
- Lead request 2026-12-10: a test reruns the parity on a mock ledger without starting the paid program:
  `test_real_run_parity` (tests/qt/test_real_run_parity.cpp, a program of mg_qt_tests linked to the command library)
  calls the commands in process with stdout/stderr captured and compares the usage refusal and `spend-total
  --key-ring-ledger <temporary absent file>` with tests/fixtures/mg1081 (and that the ledger is not created). This keeps
  analyze finding I1 (no test starts `mg_real_run`) and gives SC-004 a CTest.
- T014 (by hand, mock only): `mg_real_run` (Qt bin on PATH, offscreen) with no arguments and `spend-total
  --key-ring-ledger <temp>/none/ledger.jsonl` both equal tests/fixtures/mg1081 byte for byte after CR removal; no ledger
  folder was created.
- Targeted tests (build of 02869a2db + the parity test): build.real_run_split, build.tiers, test_real_run_parity,
  test_real_song_production, test_real_validation_authz, test_real_validation_budget, qt.real_song_resume_commits_once,
  governance.lab_bin_drop, evidence.r6_fz01_freeze_tools passed; test_real_validation_connect failed in
  shareFlagsRefusedWithoutSending (an error-text expectation of the MG-1078/1079 option refusal on the paidroute branch,
  not touched by MG-1081; reported to the lead for the slot-2 group).
- T015 (FR-009): the MG-1081 parts of the commits e03870ffc..6c6a1b306 touch CMakeLists.txt (one option), cmake/tier_manifest.cmake,
  tests/cmake/{MidiGenesisTestRunners,real_run_split_test,tiers_test}.cmake, tests/build.cmake, tests/qt/CMakeLists.txt,
  tests/qt/test_real_run_parity.cpp, tests/tools/real_validation_main.cpp, tests/fixtures/mg1081/*,
  tests/evidence/freeze_tools/freeze_tools.cmake, tests/repo_check/r6-284/lab_bin_driver.cmake,
  scripts/experiments/evidence.py (FREEZE_TOOLS) and tools/repo_check/checks/lab_bin.cpp (kExes). No src/ or include/
  file and no product CMake target is touched, so midigenesis, midigenesis_ws, midigenesis_mcp, studio and mg_evidence
  are unchanged; the src/ai/record_text and provider_audit edits in the shared commits belong to MG-1080. Besides
  mg_qt_tests and mg_real_run, mg_repo_check changes only by the FR-007 lab_bin list (the reference FR-007 requires).
