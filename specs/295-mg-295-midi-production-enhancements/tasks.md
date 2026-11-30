# Tasks: MG-295 MIDI production enhancements

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/midi-export-cli.md, quickstart.md
**Tests**: required (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Create evidence folder `.autonomy/evidence/MG-295/` and record source revision in `.autonomy/evidence/MG-295/revision.txt` (FR-015)
- [X] T002 [P] Add fixtures `tests/fixtures/production/` : `artmap_valid.json`, `artmap_bad_version.json`, `artmap_bad_pitch.json`, `artmap_reserved_cc.json`, `lanes_expression.json` (linear `cc:11` 0->127 over bar 1..2, step `pitch_bend`), `lanes_reserved.json` (`cc:121`), `lanes_unknown_track.json`, `lanes_order.json`, `lanes_range.json` (FR-005, FR-007, FR-008)

## Phase 2: Foundational (tests first)

- [X] T003 Write header-only API declarations in `include/midigenesis/export/production_midi.h` (ArticulationMap, ControllerLane, ProductionOptions, ProductionSmf, ProductionResult, builtinArticulationMap, parseArticulationMap, parseControllerLanes, buildProductionSmf, exportProductionMidi, gmProgramName) with no definitions (contract)
- [X] T004 [P] Write QtTest `tests/unit/test_production_midi.cpp` covering US1-US3 (byte identity with `writeSmf(compositionToSmf(c))` for defaults, determinism, stems with shared conductor/end, keyswitch change-only, chord lowest-note rule, tick-0 clamp, same-pitch overlap clamp, percussion skipped, collision error, cc-basic events, lane linear/step values with "round half away from zero", reserved controllers 0/32/6/38/96..101/120..127 refused, lane conflict/replace, limits, existing destination refused, no partial folder, project unchanged) and register it in `tests/CMakeLists.txt` (FR-001..FR-011)
- [X] T005 [P] Write Qt-free `tests/core_standalone/production_midi_check.cpp` (export a built composition with keyswitch-basic + lanes, re-read with `midi::readSmf`, check counts; negative map) and register `core.production_midi` (FR-016)
- [X] T006 [P] Write independent reader `tests/oracles/smf_reader_independent.py` from the SMF 1.0 structure (MThd/MTrk, VLQ, running status, meta, SysEx; no imports from repository parsers) and production oracle mode comparing every `stems.json` value, sha256, keyswitch interval and lane value derivation; prints `production ok: ... mismatches=0` (FR-014, SC-001, SC-002)
- [X] T007 [P] Write reader self-test `tests/scripts/test_smf_reader_independent.py` with hand-built bytes (running status, note-on velocity 0, meta, SysEx) and corrupt inputs (bad magic, truncated chunk, VLQ over 4 bytes, missing data byte) (FR-014)
- [X] T008 Write `tests/cmake/midi_export_test.cmake` (generate + `midi-export` with keyswitch-basic + lanes fixture) and CTest cases `cli.midi_export`, `cli.midi_export_bad_lanes`, `cli.midi_export_bad_profile`, `cli.midi_export_usage`, `cli.midi_export_exists`, `oracle.production_midi`, `oracle.smf_reader_selftest` in `tests/CMakeLists.txt` (FR-012)
- [X] T009 Build to capture the red phase into `.autonomy/evidence/MG-295/red-phase-build.log` (link errors / missing command expected)

## Phase 3: User Story 1 - Per-track export with stem metadata (P1) MVP

**Independent test**: `oracle.production_midi` over the CLI export with defaults and with mappings; byte identity unit test.

- [X] T010 [US1] Implement `buildProductionSmf` song assembly from `compositionToSmf` copy, stems = conductor + one track (same EOT), stats per stem, in `src/export/production_midi.cpp` (FR-002, FR-003, FR-004)
- [X] T011 [US1] Implement `exportProductionMidi`: staging `<dir>/<name>.partial-<clock token>`, `<name>.mid`, `stems/NN-<safe>.mid`, exclusion "empty"/"muted", refuse existing destination `production.exists`, refuse empty `production.empty`, rename into place (FR-001, FR-011)
- [X] T012 [US1] Implement `stems.json` (`mg.stems` v1, all fields of data-model.md) and `gmProgramName` table in `src/export/production_midi.cpp` (FR-009)

## Phase 4: User Story 2 - Articulation mapping (P1)

- [X] T013 [US2] Implement builtin profiles `none`, `keyswitch-basic` (24..29, velocity 100, lead=length=max(1, ppq/16)), `cc-basic` (CC 20, values 0/20/40/60/80/100) and `parseArticulationMap` with codes `artmap.*` in `src/export/production_midi.cpp` (FR-005, FR-008)
- [X] T014 [US2] Implement keyswitch/cc injection: chord rule, change-only, interval [max(0, t-lead, lastEnd[pitch]), t), tick-0 [0,length), percussion skipped, collision `articulation.keyswitch_collision` (FR-006)

## Phase 5: User Story 3 - Controller lanes (P2)

- [X] T015 [US3] Implement `parseControllerLanes` (track by 1-based index or unique name, targets, reserved list, interpolation, resolution 1..ppq*16, points by tick or bar, limits 1 MiB / 64 lanes / 200,000 events) with `lanes.*` codes (FR-007, FR-008)
- [X] T016 [US3] Implement lane rendering (step/linear, dedupe), conflict detection with existing controls and cc-basic, `replace` flag (FR-007)

## Phase 6: User Story 4 - DAW import checklist (P2)

- [X] T017 [US4] Generate `daw_import_checklist.md` in the export from metadata (tempo, meter, bars, duration, track order/names, note counts, keyswitch pitches with both name conventions, lanes) in `src/export/production_midi.cpp` (FR-010)
- [X] T018 [P] [US4] Write `docs/production/daw-import-checklist.md` (Ableton Live 12 procedure + generic DAW + record form) (FR-015)
- [X] T019 [US4] (after T020) Produce sample exports in `%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples` via the CLI and write `.autonomy/evidence/MG-295/daw-import-record.json` with status `pending_human_validation` (FR-015, SC-006)

## Phase 7: User Story 5 - CLI and studio (P3)

- [X] T020 [US5] Add `midi-export` command and usage line in `src/cli/main.cpp` per contract (exit codes 2/3/4/5) (FR-012)
- [X] T021 [US5] Add `actionExportProductionMidi` and `MainWindow::exportProductionMidiTo` in `src/gui/mainwindow.h/.cpp`; test slot in `tests/gui/test_studio.cpp` (FR-013)

## Phase 8: Polish

- [X] T022 [P] Write user guide `docs/production/midi-production-export.md`
- [X] T023 [P] Register S150-S152 in `docs/research/sources.json` + `docs/research/source-register.md` (totals, category counts, MG-295 row) and MG-295 note in `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py`
- [X] T024 Build Debug + Release; run targeted Release tests; core-only configure/build/test; save logs in `.autonomy/evidence/MG-295/`; the core check prints the export time of a 64-bar 8-track piece, recorded against the plan's 1 s bound (SC-003, SC-004, SC-005)
- [X] T025 Run historical MIDI regression tests (`test_midi`, `test_export`, bundle oracle where available) to prove unchanged hashes; save log (SC-005)

## Dependencies

T001-T002 -> T003 -> T004-T008 (parallel) -> T009 (red) -> US1 (T010-T012) -> US2 (T013-T014) and US3 (T015-T016) -> US4 (T017-T019) -> US5 (T020-T021) -> Polish. T019 needs T020.

## Parallel examples

- T004, T005, T006, T007 touch different files.
- T018, T022, T023 are documentation-only.

## Implementation strategy

MVP = US1 (defaults; byte identity), then articulations, lanes, checklist, CLI/studio; one scoped commit for the feature after targeted tests pass.

## Phase 9: Convergence

- [X] T026 Add a unit test for `articulation.controller_conflict` (cc-mode map vs existing controller events on a track) and list that code in `specs/295-mg-295-midi-production-enhancements/data-model.md`, test in `tests/unit/test_production_midi.cpp` per FR-008 (partial)
- [X] T027 Add a unit test proving stem file names stay unique and safe for duplicate, empty and unsafe track names in `tests/unit/test_production_midi.cpp` per Spec Edge Cases (partial)
- [X] T028 Document the extra `muted` stem field and lane `replace` option field of `stems.json` in `specs/295-mg-295-midi-production-enhancements/data-model.md` and `docs/production/midi-production-export.md` per FR-009 (unrequested)
