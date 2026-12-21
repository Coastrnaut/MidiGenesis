# Implementation Plan: Tracks on one MIDI channel each keep their own sound

**Branch**: `feat/g-audio-export` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1992-mg-1992-audio-render-and-preview-system-create-part-4/spec.md`

## Summary

MG-3544 gave parts that would disturb each other their own channel inside the SoundFont render, and the built-in set
renders part by part. This id proves the promise note by note in one named check over both renderers, and changes the
renderers only where the check finds a wrong note.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `audio.shared_channel_programs`; the recording stand-in of `tests/core_standalone/fluid_mock.h`

**Target Platform**: every platform of the core

**Project Type**: library (Qt-free core)

**Performance Goals**: unchanged

**Constraints**: songs without shared channels render the same bytes

**Scale/Scope**: one check program, one field in the stand-in, a repair only if needed

## Constitution Check

- I Native toolchains: C++20, CMake and the Windows preset; no platform code. Pass.
- II Local, offline, deterministic core: the check uses no library, SoundFont or device. Pass.
- III Modular engines: no boundary changes. Pass.
- Scope of the round: no model, no provider, no download, no new dependency, no music of other people. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/1992-mg-1992-audio-render-and-preview-system-create-part-4/
  spec.md  plan.md  research.md  quickstart.md  tasks.md  contracts/shared-channel.md  checklists/
tests/core_standalone/shared_channel_programs_check.cpp   the check
tests/core_standalone/fluid_mock.h                        records program, bank and note starts in order
tests/fluidsynth/CMakeLists.txt                           registration
src/export/fluidsynth.cpp, src/export/audio.cpp           only if the check finds a gap
```

**Structure Decision**: the check stands beside the other SoundFont checks and links the core only.

## Complexity Tracking

None.
