# Quickstart: Pack and clip placement check

1. Build through the build token (target `mg_oracle_daw_pack`).
2. `ctest --preset agent-ninja-release -R "^daw\.pack_placement$" -j 4 --timeout 900 --output-on-failure`
   Expected: pass, `pack placement: OK (agree + 5 planted + 1 trim info)`.
3. Manual: `build/windows-msvc-ninja/Release/mg_oracle_daw_pack.exe tests/daw/fixtures/pack tests/daw/fixtures/pack/report.json`
   prints five `agree` lines and exit 0.

Host part (not run here): a REAPER pack import writing this report is an owner/operator step (MG-1090/MG-1091).

## Results

- Direct run: `mg_oracle_daw_pack tests/daw/fixtures/pack tests/daw/fixtures/pack/report.json` printed five `agree`
  lines and `pack placement: checks=5 differ=0 info=0`, exit 0.
- Run t1089a (2026-12-10, slot-8 Ninja Release, test token, `^daw\.|^(governance|docs)\.`, `-j 4 --timeout 900`):
  402 tests, 398 passed. `daw.pack_placement` passed (`pack placement: OK (agree + 5 planted + 1 trim info)`), as did
  `governance.oracle_independence`, `governance.r6_pin_manifest` and `governance.cmake_script_policy`.
- The 4 failures are outside this group and unchanged by it: `governance.r6_evidence_build_record` (EBR-007),
  `governance.r8_dispositions` (19 MISSING `governance.r8_*` rows), `governance.r8_loc_census` (20 `resources/*`
  DEFECT rows), `governance.r6_ledger_cpp_record_diff` (case 17-extend-append).
- Host pack import: not run (no REAPER); nothing here claims a host pass.

