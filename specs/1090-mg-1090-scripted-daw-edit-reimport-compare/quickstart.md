# Quickstart: Scripted DAW edit and reimport compare

Part A:
1. Build target `mg_oracle_daw_delta` through the build token.
2. `ctest --preset agent-ninja-release -R "^daw\.edit_delta$" -j 4 --timeout 900` → pass.
3. Manual: `mg_oracle_daw_delta tests/daw/fixtures/odd_meter_schema2/reports/odd_meter.json tests/daw/fixtures/delta/after.json Keys:0:pitch:+1` → `edit agree`, exit 0.

Part B (owner, after the REAPER install; not run here): `cmake -DREAPER=<reaper.exe> -DOUT_DIR=<dir> -P cmake/owner/reaper_roundtrip.cmake`.

## Results

Part A only (host-free):
- Direct run: `mg_oracle_daw_delta <odd_meter_schema2 report> tests/daw/fixtures/delta/after.json Keys:0:pitch:+1`
  printed `edit agree` and `edit delta: tracks=2 notes=16 differ=0`, exit 0.
- Run t1090a (2026-12-10, slot-8 Ninja Release, test token, `^daw\.|^(governance|docs)\.`, `-j 4 --timeout 900`):
  403 tests, 400 passed. `daw.edit_delta` passed (`edit delta: OK (2 agree + 5 planted + usage)`), with all other
  `daw.*` tests, `governance.oracle_independence`, `governance.r6_pin_manifest` and `governance.cmake_script_policy`.
- The 3 failures are outside this group and unchanged by it: `governance.r6_evidence_build_record` (EBR-007),
  `governance.r8_dispositions` (19 MISSING `governance.r8_*` rows), `governance.r8_loc_census` (20 `resources/*`
  DEFECT rows).

Part B (T009-T012, owner host roundtrip): not implemented and not run; it waits for the owner's REAPER install.
No host, tested-in-REAPER or tested-in-Live claim is made.

