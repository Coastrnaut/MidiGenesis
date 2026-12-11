# Quickstart: DAW report schema 2 and exact comparator

Prerequisite: Release Ninja build of the slot (`mg_repo_check`).

1. Build (through the build token): `cmake --build --preset agent-ninja-release` (target `mg_repo_check`).
2. Run the new tests (through the test token):
   `ctest --preset agent-ninja-release -R "^daw\.reaper_schema" -j 4 --timeout 900 --output-on-failure`
   Expected: both pass; schema2 prints `reaper schema2 exact: OK (agree + 7 planted + 2 malformed)`.
3. Manual look at one planted case: copy `tests/daw/fixtures/odd_meter_schema2` to a scratch folder, change the Keys
   note at 480 from pitch 67 to 65 in `reports/odd_meter.json`, run
   `build/windows-msvc-ninja/Release/mg_repo_check.exe daw-reaper-reports <copy>`: exit 1, a `notes_exact DIFFER`
   line naming the 67 note as missing and the 65 note as extra; `note_counts` and `pitch_range` agree.
4. Regression: `ctest ... -R "^governance\.daw_(reaper|ableton)_reports$"` passes on the archived evidence where
   present (absent evidence prints "local evidence not available").

Host part (not run here): a REAPER run with the updated script writes schema 2 reports; that is an owner/operator
step (MG-1090/MG-1091). Until then R8F22-AC01/AC03 host parts are "not run".

## Results

Slot-8 Ninja Release build through the build token (rc=0); targeted runs through the test token, `-j 4 --timeout 900`:

- Run t1088d (2026-12-10, `^daw\.|^(governance|docs)\.` plus the CLI suite touched by the install tree): 402 tests,
  396 passed. `daw.reaper_schema2_exact`, `daw.reaper_schema1_unchanged`, `governance.daw_reaper_reports`,
  `governance.daw_ableton_reports` and `cli.r8_install_tree_offline` passed. Feature failures fixed afterwards:
  `governance.r6_pin_manifest` (input manifests now listed in tests/fixtures/pins-manifest.json) and
  `governance.cmake_script_policy` (cmake_minimum_required in the driver).
- Run t1089a (2026-12-10, `^daw\.|^(governance|docs)\.`, with MG-1089): 402 tests, 398 passed, including all `daw.*`,
  `governance.r6_pin_manifest`, `governance.cmake_script_policy` and `governance.oracle_independence`.
- The 4 remaining failures are outside this group and unchanged by it: `governance.r6_evidence_build_record` (EBR-007),
  `governance.r8_dispositions` (19 MISSING `governance.r8_*` rows), `governance.r8_loc_census` (20 `resources/*`
  DEFECT rows), `governance.r6_ledger_cpp_record_diff` (case 17-extend-append; the ledger is unchanged on this branch).
- `^repo_check\.` matches no registered test (`ctest -N` total 0); the comparator is covered by the daw.* tests.

