# Implementation Plan: Chord-tone-fit alarm in compiler diagnostics

**Branch**: `feat/r7-g050-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

After a successful compile of a plan with GENRE, the compiler reads the genre profile's `harmony.chord_tone_ratio` band
(MG-635). When the upper edge is below 1.00 it computes the song's catalogued metrics and, when the known value is
strictly above the edge, adds one note `mgl.compile.chord_tone_fit` at `/genre`. A small public helper decides the
alarm from (genre, value) so the edge case "exactly at the edge" is testable without crafting a song.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets
**Primary Dependencies**: mg_core only (mgl compiler, generators/genre_profiles, analysis); no Qt
**Storage**: none
**Testing**: CTest, a check program in mg_core_tests (`mgl.chord_tone_fit_alarm`)
**Target Platform**: Windows x64 (primary), Linux, macOS
**Project Type**: library + CLI
**Performance Goals**: no extra work for compiles without GENRE or without a band edge below 1.00
**Constraints**: diagnostics only; compiled song bytes unchanged; no new threshold; no provider
**Scale/Scope**: one note code, one helper, one registry row, one test

## Constitution Check

- Qt-free core: the compiler and analysis are mg_core; no Qt. PASS
- Offline, no provider, no spend: PASS
- Diagnostics carry a stable registered code (MG-1407/735): new registry row. PASS
- MGL grammar unchanged: no grammar change. PASS
- No metric registry rows, no quality claim: the text says the band is engine-calibrated, not a quality target. PASS

## Project Structure

```text
include/midigenesis/mgl/compiler.h      # chordToneFitAlarm(genre, ratio) declaration, kChordToneFitCode
src/mgl/compiler.cpp                    # helper; call in compileImpl after a successful compile
src/mgl/diagnostic_registry.cpp         # row mgl.compile.chord_tone_fit (n, n, template, unreachable note)
tests/mgl/chord_tone_fit_check.cpp      # new check program
tests/mgl/CMakeLists.txt                # mgl.chord_tone_fit_alarm
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the new test
generated catalogues                    # cmake/regen_generated.cmake
```

**Structure Decision**: the alarm sits in compileImpl (the public compile path, after the GENRE fills), so every surface
that prints compile diagnostics shows it.

## Complexity Tracking

None.
