# Implementation Plan: Sound cues in the piano roll

**Branch**: `feat/g-musician-tools` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2218-mg-2218-rs-017-residual-no-sonification-or-earcon-code-in-src-git-gr/spec.md`

## Summary

A Qt-free part in mg_core classes a place (`roll::placeAt`), steps the listening position (`roll::listenStep`) and makes the three
short sounds (`roll::cueSound`). The layered roll binds N and Shift+N, says the place and emits `placeReached`. A small studio
object, `RollSoundCues`, listens to that signal, owns the stored choice and plays the cue through the studio's preview player class
when nothing else is playing. A checkable View command switches it.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the roll

**Primary Dependencies**: roll scene and snap grid, region locks, `qt::PreviewPlayer`, `qt::TransportService` (read only)

**Storage**: per-user settings key `ui/rollSoundCues`; absent means off

**Testing**: CTest `backlog.cap_0577.ac01_piano_roll_earcons` (Qt-free) and `gui.piano_roll_earcons` (studio, offscreen, no device)

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: classing a place takes less than 5 ms on the stress song; the cues are made once

**Constraints**: mg_core links no Qt; the shared play position is not touched; no network

**Scale/Scope**: one roll, three cues, one command, two keys

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: the sounds are computed, the same every time. PASS.
- **III Modular engines, safe optional integrations**: Qt-free part in the core, sound in the studio layer. PASS.
- **IV MIDI correctness**: the song is only read. PASS.
- **V Proportionate, honest verification**: planted faults for "one cue for all" and "no cue". PASS.
- **VI No unsupported claims**: no claim about how the cues are liked. PASS.
- **VII Provenance and privacy**: sounds are computed by us; nothing leaves the machine. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/pianoroll/sound_cues.h, src/pianoroll/sound_cues.cpp   # place, step, sounds
src/gui/pianoroll_raster.h/.cpp                                            # N, Shift+N, placeReached
src/gui/roll_sound_cues.h/.cpp                                             # choice and playing
src/gui/mainwindow.h/.cpp                                                  # View command
src/gui/shortcut_help.cpp, tools/repo_check/data/ux/keyboard.md            # keys in the help
src/shell/levels.cpp, resources/ux/ia-catalogue.json, tests/cli/studio/    # maps of commands
tests/core_standalone/pianoroll_sound_cues_check.cpp, tests/pianoroll.cmake
tests/gui/test_roll_sound_cues.cpp, tests/shell.cmake
```

**Structure Decision**: the existing split of roll logic (core) and roll widget (studio).
