# Implementation Plan: MG-295 MIDI production enhancements

**Branch**: `worktree-agent-a806927c512af0e77` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free "production MIDI" export to `mg_core` (`include/midigenesis/export/production_midi.h`,
`src/export/production_midi.cpp`). It takes a `Composition`, an articulation map (built-in `none`,
`keyswitch-basic`, `cc-basic` or a versioned JSON file) and optional controller lanes (versioned JSON), builds
the full-song SMF from the existing `midi::compositionToSmf` output (unchanged writer; with defaults the result is
byte-identical), injects keyswitch notes / articulation controllers and lane events into a copy, and writes a
folder atomically: `<name>.mid`, `stems/NN-<name>.mid` (conductor track of the full song + one track, so every
stem has the same tempo map, markers and end), `stems.json` (`mg.stems` v1) and `daw_import_checklist.md`
generated from the metadata. The CLI gains `midigenesis midi-export` with flags; the studio gains one File-menu
action. Verification uses a new independent standard-library Python SMF reader written from the SMF 1.0
specification (S085 context; RP-001 not in the repository) that re-derives every metadata value, keyswitch
position and lane value. The real Ableton Live 12 import is a separate human validation, recorded pending.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (Debug, Release), core-only preset; Python 3.10+ stdlib for the oracle

**Primary Dependencies**: mg_core (`midi::compositionToSmf`, `midi::writeSmf`, `midi::writeFileAtomic`, `Json`, `sha256Hex`, `exporter::safeFileName`, `TimeMap`); Qt Widgets only in the studio action

**Storage**: files only; nothing persisted in settings

**Testing**: QtTest `test_production_midi` (unit; pure core API), core-only `production_midi_check` (every preset),
`cli.midi_export*` CTest cases (CMake script mode), `oracle.production_midi` (independent Python reader over the
CLI's reference export), `oracle.production_midi_negative` (reader self-test on corrupt files), studio test slot in
`test_studio`

**Target Platform**: Windows 11 x64

**Project Type**: library + CLI + desktop app

**Performance Goals**: export of a 64-bar, 8-track piece under 1 s; lane rendering bounded by 200,000 events

**Constraints**: no network; mg_core without Qt; existing MIDI/bundle bytes and fixture hashes unchanged; inputs
size-bounded (1 MiB JSON); deterministic output; no partial folder on failure; never overwrite a destination

**Scale/Scope**: up to 256 tracks (SMF reader limit), 64 lanes

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | MSVC/CMake presets; Qt only in the studio action; Python only as test oracle | PASS |
| II Offline deterministic core | No network, no Qt in core; byte-identical repeat exports | PASS |
| III Modular engines, safe integrations | Export-time transforms on a copy; project/locks unchanged; no DAW automation | PASS |
| IV MIDI correctness | Existing writer reused; legal ranges enforced; reserved controllers refused; independent reader verifies | PASS |
| V Test-first evidence | Red build log `.autonomy/evidence/MG-295/red-phase-build.log` before implementation | PASS |
| VI Honest quality | DAW import recorded `pending_human_validation`; never claimed passed | PASS |
| VII Provenance, license | No copied music, no vendor articulation sets; sources S150-S152 registered; RP-001 not committed | PASS |

Post-design re-check: PASS (no new dependency, no process or network surface; the CLI command only reads the
input file and the optional JSON files the user names).

## Project Structure

```text
include/midigenesis/export/production_midi.h   # new: ArticulationMap, ControllerLane(s), ProductionOptions, exportProductionMidi, buildProductionSmf, gmProgramName
src/export/production_midi.cpp                 # new
src/cli/main.cpp                               # new `midi-export` command + usage line
src/gui/mainwindow.h/.cpp                      # File > "Export production MIDI..." (actionExportProductionMidi) + exportProductionMidiTo()
tests/unit/test_production_midi.cpp            # new QtTest (core API, negatives, byte-identity, determinism)
tests/core_standalone/production_midi_check.cpp# new Qt-free check (core-only preset)
tests/oracles/smf_reader_independent.py        # new independent SMF reader + production oracle
tests/scripts/test_smf_reader_independent.py   # new reader self-test (hand-built bytes, corrupt files)
tests/cmake/midi_export_test.cmake             # new: generate + midi-export reference package via CLI
tests/fixtures/production/*.json               # new small fixtures: maps and lanes (valid + invalid)
tests/gui/test_studio.cpp                      # new slot exportProductionMidi
tests/CMakeLists.txt                           # MG-295 block
docs/production/daw-import-checklist.md        # new: Ableton Live 12 and generic DAW import procedure + record form
docs/production/midi-production-export.md      # new user guide (formats, flags, profiles)
docs/research/{sources.json,source-register.md,round2-musical-intelligence.md}  # S150-S152, MG-295 note
.autonomy/evidence/MG-295/                     # red phase, builds, tests, oracle, daw-import-record.json (pending)
```

**Structure Decision**: one new core module beside the existing exporters; the MG-101/MG-103 bundle and its
`tracks/` files are deliberately left unchanged (historical hashes), the production export is a separate output.

## Migration and compatibility

- `compositionToSmf`, `writeSmf`, `exportBundle` untouched; test asserts production full-song bytes with default
  options equal `writeSmf(compositionToSmf(c))`.
- New JSON formats are versioned (`mg.articulation_map` v1, `mg.controller_lanes` v1, `mg.stems` v1); other
  versions are refused.

## Gate for acceptance

1. Independent MIDI parser: `oracle.production_midi` reports `production ok ... mismatches=0`; negative self-test passes.
2. Actual DAW import: human-only; `daw-import-record.json` status `pending_human_validation`, samples in
   `%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples` (not committed).

## Complexity Tracking

None.
