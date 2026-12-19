# Implementation Plan: MG-1499 triplet variants audition

**Branch**: `feat/g017-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free functions in the export module (namespace `mg::audio`, new files `triplet_audition.h/.cpp`, disjoint from G016's
`accent_audition`): `tripletVariants(song, passage)` cuts the passage out of the song (moved to tick 0, tempo and meter
of the passage start) and returns two songs: the triplet-lead variant (lead note starts snapped to the nearest
eighth-note triplet of their beat, collisions dropped, lengths cut at the next lead note) and the triplet-percussion
variant (passage unchanged plus a maracas track on the drum channel, three notes per beat). `tripletAudition(song,
passage, options)` renders both with `audio::render` and joins them with one second of silence, reporting each part's
start time and the counts. The song is taken by const reference; nothing is written.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `Composition`, `TimeMap` (`barToTick`, `ticksPerBeat`, `meterAtBar`, `bpmAt`, `ppq`),
`audio::render`, `audio::Buffer`.
**Storage**: none.
**Testing**: `tests/core_standalone/triplet_audition_check.cpp` (runner `mg_core_tests`) registered in
`tests/evaluation/CMakeLists.txt` as `backlog.cap_0163.ac01_triplet_variants_side_by_side`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: two renders of the passage (default 8 bars).
**Constraints**: Qt-free, offline, the song never mutated; no existing behaviour changes.
**Scale/Scope**: ~180 lines, one header, one test.

## Constitution Check

- Principle II (local, offline, deterministic core): pass.
- Principle IV (MIDI correctness): pass (variants validated; drum notes identical to the song's in the passage).
- Principle V (verification): pass (planted song: triplet grid, added percussion count, both parts audible and
  different, refusals, song unchanged).
- Principle VI: pass (no listening claim; signal level and note positions only).

## Project Structure

```text
include/midigenesis/export/triplet_audition.h     new
src/export/triplet_audition.cpp                   new (globbed into mg_core)
tests/core_standalone/triplet_audition_check.cpp  new
tests/evaluation/CMakeLists.txt                       registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/triplet-audition.md](contracts/triplet-audition.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
