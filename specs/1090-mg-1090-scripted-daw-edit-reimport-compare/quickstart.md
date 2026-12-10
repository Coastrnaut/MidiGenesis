# Quickstart: Scripted DAW edit and reimport compare

Part A:
1. Build target `mg_oracle_daw_delta` through the build token.
2. `ctest --preset agent-ninja-release -R "^daw\.edit_delta$" -j 4 --timeout 900` → pass.
3. Manual: `mg_oracle_daw_delta tests/daw/fixtures/odd_meter_schema2/reports/odd_meter.json tests/daw/fixtures/delta/after.json Keys:0:pitch:+1` → `edit agree`, exit 0.

Part B (owner, after the REAPER install; not run here): `cmake -DREAPER=<reaper.exe> -DOUT_DIR=<dir> -P cmake/owner/reaper_roundtrip.cmake`.

## Results
(filled in by implement)
