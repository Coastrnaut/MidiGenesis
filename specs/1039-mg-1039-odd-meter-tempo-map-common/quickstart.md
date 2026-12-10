# Quickstart: MG-1039
1. Build `mg_core_tests` and `mg_oracle_smf` through the build token.
2. `ctest -R "^(export\.smf_pack_timebase|export\.smf_contract|oracle\..*)$"` through the test token.
3. Targeted: production tests (`-R "production"`), `^(governance|docs)\.`.

## Results (slot-8, round8/mg-1037-1041-smf)

- `export.smf_pack_timebase`: passed, 9 checks (song plus four stems of the AC04 fixture, song and stem of AC03; bars
  and microseconds within 1 us, stem first ticks, end ticks, one conductor, stems.json meter bars, checklist lines and
  host note), 3 planted wrong values rejected (note moved one tick, stripped leading silence, wrong meter bar).
- `export.smf_contract` and `oracle.smf_contract`: still pass.
- Decision (convergence T018): `export.smf_pack_timebase` uses TIMEOUT 600 instead of the 300 of T010; it took about
  145 s under `-j 4` beside other export tests on a loaded machine (about 1 s when alone).
- Targeted run with MG-1040 and MG-1041: see the MG-1041 quickstart (one combined run for the group).
