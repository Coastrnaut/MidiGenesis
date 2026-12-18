# Implementation Plan: Sound export records the SoundFont and its licence (MG-3522)

**Branch**: `feat/mg-3522-soundfont-record` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3522-mg-3522-audio-export-soundfont-licence/spec.md`

## Summary

A sound file written with a SoundFont gets a small deterministic JSON record beside it
(`<sound>.soundfont.json`) holding the SoundFont's file name, SHA-256 and licence text (or `unknown`) and the sound
file's name, SHA-256 and size. The backend interface gains an optional "SoundFont in use" description; the FluidSynth
backend fills it from its configuration (the licence comes from the approval that admitted the SoundFont). `renderWav`
and the production bundle write the record only when the backend reports a SoundFont, so oscillator outputs keep every
byte. A core check compares a record with sound bytes (`soundfont_record.mismatch`, `soundfont_record.invalid`).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: none new; the core's Json and sha256Hex helpers, `midi::writeFileAtomic`
**Storage**: files beside the sound file
**Testing**: a Qt-free standalone check `core.soundfont_record` (mg_core_tests, mock FluidSynth table from
`tests/core_standalone/fluid_mock.h`), plus the existing fluidsynth, export and bundle tests as regression
**Target Platform**: Windows x64 (record of run), Linux and macOS development platforms
**Project Type**: desktop application with a Qt-free core library
**Performance Goals**: one SHA-256 of the sound bytes already in memory per record; negligible next to rendering
**Constraints**: Qt-free core (FR-009); no network; no SoundFont read for the record; WAV bytes unchanged (FR-007)
**Scale/Scope**: one new core header and source, small edits to `fluidsynth.h/.cpp`, `package.h/.cpp`, the qt loader
and the `studio listen` host (licence pass-through only)

## Constitution Check

- Principle I (platforms): no platform code; Windows outputs of oscillator renders byte-identical. PASS
- Qt-free core: the record and check live in `src/export` (mg_core) and use no Qt. PASS
- Offline default: no network, no provider. PASS
- Privacy: no folder path, user name, approver or time stamp in the record (FR-005). PASS
- Preserve historical fixture hashes: oscillator outputs and bundles unchanged; FluidSynth bundles gain one listed
  file, which no frozen record depends on (bundles are only made by the GUI export with FluidSynth). PASS
- MIT licence and SoundFont rights: strengthens the MG-294 rule that each SoundFont keeps its own licence. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3522-mg-3522-audio-export-soundfont-licence/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/soundfont-record.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/soundfont_record.h   (new: record text, check, write helper)
src/export/soundfont_record.cpp                 (new)
include/midigenesis/export/package.h            (SynthBackend::soundFont(), SoundFontUse)
include/midigenesis/export/fluidsynth.h + src/export/fluidsynth.cpp   (licence in FluidSynthConfig, soundFont())
src/export/package.cpp                          (renderWav and exportBundle write the record)
src/qt/fluidsynth_loader.cpp                    (pass approval->license)
src/cli_ws/studio_host.cpp                      (pass entry->license; the listen packet itself is unchanged)
tests/core_standalone/soundfont_record_check.cpp (new) registered in tests/fluidsynth/CMakeLists.txt
```

**Structure Decision**: core feature in the export unit; callers outside the core only pass the licence they already hold.

## Complexity Tracking

None.
