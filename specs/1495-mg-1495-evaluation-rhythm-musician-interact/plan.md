# Implementation Plan: MG-1495 accent-shift audition

**Branch**: `feat/g016-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free functions in the export module (namespace `mg::audio`): `accentShiftedCopy(song, shift)` returns a copy of the
song in which each track's accent pattern (mean velocity per sixteenth position of the bar, per meter) is moved `shift`
sixteenths, without moving any note in time; `accentShiftAudition(song, shift, options)` renders that copy with the
built-in offline synthesizer (`audio::render`) and returns the audio with the shift and the changed-note count. The song
is taken by const reference and nothing is written.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `Composition`, `TimeMap::tickToBar` / `ticksPerBar` / `meterAtBar` / `ppq`, `audio::render`,
`audio::describe` (tests), `midi::compositionToSmf` / `writeSmf` (tests, byte identity).
**Storage**: none (nothing written to disk).
**Testing**: `tests/core_standalone/accent_audition_check.cpp` (runner `mg_core_tests`) registered in
`tests/core/CMakeLists.txt` as `backlog.cap_0162.ac01_audition_shifted_accent_grid`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: one pass to build patterns, one to apply; the render dominates (seconds of audio for the test).
**Constraints**: Qt-free, offline (no network, no external program), the song never mutated; no existing file's
behaviour changes.
**Scale/Scope**: ~120 lines, one header, one test program.

## Constitution Check

- Principle II (local, offline, deterministic core): pass (built-in synth, no I/O).
- Principle IV (MIDI correctness): pass (the song and its exported bytes are checked identical after the audition).
- Principle V (verification): pass (planted accent pattern, shift 4 moves it, shift 0 and 16 keep it, flat song
  changes nothing, empty song refused, audible output).
- Principle VI: pass (no listening claim: the test checks the signal level and the velocities only).

## Project Structure

```text
include/midigenesis/export/accent_audition.h        new
src/export/accent_audition.cpp                      new (globbed into mg_core)
tests/core_standalone/accent_audition_check.cpp     new
tests/core/CMakeLists.txt                           registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/accent-audition.md](contracts/accent-audition.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
