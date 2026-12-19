# Implementation Plan: MG-1486 playability profile

**Branch**: `feat/g016-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only analysis in mg_core: `playabilityProfile(song)` resolves each pitched part to its instrument with the
MG-618 rule (`theory::instrumentInSong(song, role, program)`, which adds the song's tuning to `instrumentForTrack`), then at every note onset counts the part's sounding notes
against the instrument's `maxPolyphony` and, for keyboard instruments listed in a new hand-span table (acoustic_piano,
electric_piano: 2 hands, 14 semitones each), splits the sounding pitches greedily from the lowest into hand groups.
Each over-limit note is a located finding (part, tick, 1-based bar and beat, pitch and name, measured value, limit,
instrument). `playabilityText` gives one line per finding, one per part, then totals.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `Composition`, `TimeMap::tickToBar` / `barToTick` / `ticksPerBeat`,
`theory::instrumentInSong` (low_tuning.h), `theory::midiPitchName`.
**Storage**: none.
**Testing**: `tests/analysis/playability_profile_check.cpp` (runner `mg_core_tests`) registered in
`tests/analysis/CMakeLists.txt` as `core.analysis.playability_profile`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: per part, notes sorted by onset; sounding set per onset found by a sweep over earlier notes
(quadratic in the worst case per part, fine at song sizes, capped by the existing 50000-note song limits elsewhere).
**Constraints**: Qt-free, read-only, deterministic; `InstrumentProfile`, the instrument table entries and `hardGate`
are not edited (no golden changes).
**Scale/Scope**: ~150 lines, one header, one test program.

## Constitution Check

- Principle II (local, deterministic, Qt-free core): pass (pure function in mg_core, no I/O).
- Principle IV (MIDI correctness): pass (reads the score only; nothing written).
- Principle V (proportionate verification): pass (planted song with one-note, two-note and keyboard parts, drums,
  touching notes and a within-limit part).
- Principle VI (no unsupported claims): pass (the hand span is labelled a playable estimate; findings are descriptions
  of limits, not quality verdicts). No metric value or CHART input changes.

## Project Structure

```text
include/midigenesis/analysis/playability_profile.h   new
src/analysis/playability_profile.cpp                 new (globbed into mg_core)
tests/analysis/playability_profile_check.cpp         new
tests/analysis/CMakeLists.txt                        registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/playability-profile.md](contracts/playability-profile.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
