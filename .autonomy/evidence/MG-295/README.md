# MG-295 MIDI production enhancements - evidence

Agent light checks (no full gate; the lead runs the batch gate). Base revision: see `revision.txt`.

| Item | Evidence | Result |
|---|---|---|
| Red phase (tests before implementation) | `red-phase-build.log` | link errors for the declared API, as expected |
| Debug build, /W4 /WX | `build-debug.log` | 0 warnings, 0 errors |
| Release build (+ rebuild after convergence) | `build-release.log`, `build-release-converge.log` | 0 warnings, 0 errors |
| Targeted + regression Release tests (MG-295 tests, all `cli.*`, `test_midi`, `test_export`, `oracle.export_bundle`, `test_studio`, `core.standalone`, research/architecture/threat governance) | `ctest-release-targeted.log` | 128/128 passed |
| Qt-free core preset configure + Debug build | `core-configure.log`, `core-build-debug.log` | 0 warnings, 0 errors |
| Core-only targeted tests (`core.*`, `cli.*`, production/oracle tests) | `ctest-core-debug-targeted.log` | 140/140 passed |
| Export time, 64-bar 6-track piece, Release | `perf-release.log` | 6 ms (plan bound 1 s) |
| Independent MIDI parser (acceptance 1) | `oracle.production_midi`, `oracle.production_midi_fixture`, `oracle.production_midi_negative`, `oracle.smf_reader_selftest` in the CTest logs; `daw-samples-oracle.log` | mismatches=0 on every export; 6 tampered exports and 9 corrupt files rejected |
| Historical MIDI bytes preserved | `test_production_midi` (default options = `writeSmf(compositionToSmf(c))`), `cli.midi_export` (default song = `generate --out` bytes), `test_midi`, `test_export`, `oracle.export_bundle` unchanged and passing | preserved; no fixture hash changed |
| Actual DAW import (acceptance 2) | `daw-import-record.json`, samples log `daw-samples.log` | **pending human validation** (owner, Ableton Live 12 Standard) |

## DAW samples (not committed)

Written by the Debug CLI to `%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples`:

- `01-synthwave-default` - default options (song equals the regular export)
- `02-synthwave-keyswitch-lanes` - `keyswitch-basic` + `tests/fixtures/production/lanes_expression.json`
- `03-synthwave-cc-basic` - articulation controller 20
- `04-jazz-user-map` - user map `tests/fixtures/production/artmap_valid.json`
- `05-articulation-fixture-keyswitch` - the unit-test articulation fixture (changes, chord, clamps) + lanes, `--exclude-muted`

Each folder has its own `daw_import_checklist.md`; the procedure is `docs/production/daw-import-checklist.md`.
Nothing here claims the DAW import passed.
