# Quickstart: Pack and clip placement check

1. Build through the build token (target `mg_oracle_daw_pack`).
2. `ctest --preset agent-ninja-release -R "^daw\.pack_placement$" -j 4 --timeout 900 --output-on-failure`
   Expected: pass, `pack placement: OK (agree + 5 planted + 1 trim info)`.
3. Manual: `build/windows-msvc-ninja/Release/mg_oracle_daw_pack.exe tests/daw/fixtures/pack tests/daw/fixtures/pack/report.json`
   prints five `agree` lines and exit 0.

Host part (not run here): a REAPER pack import writing this report is an owner/operator step (MG-1090/MG-1091).

## Results
(filled in by implement)
