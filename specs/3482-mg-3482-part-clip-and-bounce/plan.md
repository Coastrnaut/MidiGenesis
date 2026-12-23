# Implementation Plan: MG-3482 one part as a named clip with an audition file (part 1 of 2)

**Branch**: `feat/r7-g091-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One new Qt-free export unit makes a part clip: the chosen track's notes that start in the chosen section, moved to start
at tick 0, written as a MIDI file named "<song> - <part> - <section>", and an audition WAV made by the existing original
offline synthesizer: lead-in silence, the solo part for the section's length in song time, then the tail.

## Technical Context

**Language/Version**: C++20 (MSVC, warnings as errors)
**Primary Dependencies**: mg_core (midi writer, audio::render, encodeWav16, exporter::safeFileName)
**Storage**: two files in a chosen folder
**Testing**: CTest, driver `tests/core_standalone/mg3482_part_clip_check.cpp`, tests `backlog.mg3482.ac01..ac02`
**Target Platform**: Windows x64 (same code on Linux and macOS)
**Project Type**: library (mg_core export)
**Performance Goals**: one render of a solo track
**Constraints**: song only read; no existing export changes; no provider; tests write to the temp folder only
**Scale/Scope**: one header, one source, two tests

## Constitution Check

- Qt-free core: export module, no Qt. PASS
- Offline default: original synthesizer, no download, no network. PASS
- Preserve hashes: new function only; existing exports untouched. PASS
- No copied music: synthetic fixtures. PASS

## Project Structure

```text
include/midigenesis/export/part_clip.h          new
src/export/part_clip.cpp                        new
tests/core_standalone/mg3482_part_clip_check.cpp new
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: beside production_midi (MG-1040 section clips) but in its own file so that code is untouched.

## Complexity Tracking

None.

## Post-design Constitution Check

PASS on every row after data-model.md and the contract.
