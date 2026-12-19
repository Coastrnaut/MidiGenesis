# Implementation Plan: MG-1463 final-chorus key lift

**Branch**: `feat/w1-g014-evaluation` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`ComposeRequest` gains `finalChorusLift` (semitones, -11..11, default 0). With a non-zero lift, `composeSong` finds the
final chorus (last section of type `chorus`), and after every track is built, grooved and humanized (after channel
assignment, before ids) raises every pitched note that starts at or after the final chorus, rewrites the chords from there in the
lifted key from their roman numerals, records one `KeyChange` at the final chorus's bar and adds a report note. 0 keeps
the existing route byte for byte.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `theory::romanToChord`, `theory::keyPrefersFlats` (chord rewrite in the lifted key);
`Composition::keyChanges` (score.h).
**Storage**: none.
**Testing**: core program `tests/core_standalone/final_chorus_lift_check.cpp` in the `mg_core_tests` runner, registered
in `tests/generators/CMakeLists.txt` as `core.arrangement.final_chorus_lift`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: one linear pass over the notes and chords.
**Constraints**: Qt-free and network-free core; deterministic; default output unchanged.
**Scale/Scope**: ~60 lines in song.cpp, one header field, one test program.

## Constitution Check

- Principle II (offline, deterministic, Qt-free core): pass. src/generators is in mg_core.
- Principle IV (verified MIDI correctness): pass. Lifted pitches are kept in 0..127; the key change is a normal score
  key change that `validateComposition` checks.
- Principle V (proportionate verification): pass. One planted comparison test covers every FR.
- Principle VI (honest claims): pass. No quality claim; the test checks structure only.

## Project Structure

```text
include/midigenesis/generators/song.h          ComposeRequest::finalChorusLift
src/generators/song.cpp                        applyFinalChorusLift step in composeSong
tests/core_standalone/final_chorus_lift_check.cpp   new
tests/generators/CMakeLists.txt                registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/compose-request.md](contracts/compose-request.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
