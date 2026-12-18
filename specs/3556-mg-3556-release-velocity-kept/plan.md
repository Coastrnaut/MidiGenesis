# Implementation Plan: Note release velocity is kept

**Branch**: `feat/mg-3556-3560` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3556-mg-3556-release-velocity-kept/spec.md`

## Summary

A note gets an optional release velocity (`Note::releaseVelocity`, 0 = none). The MIDI reader keeps it only when asked (`ImportOptions::keepReleaseVelocity`, `OpenOptions::keepReleaseVelocity`, both off by default); the studio's MIDI import and `midigenesis_ws import` ask for it. The score's stored form adds a ninth value to a note only when it has one. The one MIDI writer (`compositionToSmf`, used by every export) writes it on the note-off, else 64 as today. Every other reader keeps the default, so charts, decompiling, analysis, identity and re-import checks read as before.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new
**Storage**: the composition JSON's compact note array gains an optional ninth element
**Testing**: new `tests/core_standalone/release_velocity_check.cpp` (Qt-free, mg_core), registered as `core.release_velocity_round_trip`; existing golden, pin and regression checks prove SC-002
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: Qt-free core plus two callers (GUI import, workspace CLI import)
**Constraints**: Qt-free core; existing bytes and hashes unchanged for notes without a release velocity
**Scale/Scope**: score.h/.cpp, validate.cpp, smf.h/.cpp, song_open.h/.cpp, ws_cli.cpp, mainwindow.cpp, one test

## Constitution Check

- I. Native toolchains: C++ and CMake. Pass.
- II. Deterministic, Qt-free core: the field, reader and writer live in mg_core; the stored form is unchanged without the field. Pass.
- Preserve historical fixture hashes: no fixture or pinned song carries a release velocity, so no hash changes. Pass.
- V. Proportionate verification: one round-trip case plus the existing golden checks. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3556-mg-3556-release-velocity-kept/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/release-velocity.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/score.h        # Note::releaseVelocity
src/core/score.cpp                      # stored form: optional ninth note value
src/core/validate.cpp                   # range 0..127
include/midigenesis/midi/smf.h          # ImportOptions::keepReleaseVelocity
src/midi/smf.cpp                        # reader keeps it when asked; writer writes it
include/midigenesis/midi/song_open.h    # OpenOptions::keepReleaseVelocity
src/midi/song_open.cpp                  # passes it on
src/cli_ws/ws_cli.cpp                   # midigenesis_ws import asks for it
src/gui/mainwindow.cpp                  # the studio's MIDI import asks for it
tests/core_standalone/release_velocity_check.cpp
```

**Structure Decision**: an opt-in on the reader, set by the two person-facing imports, keeps every other path byte-identical.

## Complexity Tracking

No violations.
