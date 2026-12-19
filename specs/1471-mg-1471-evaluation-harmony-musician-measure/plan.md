# Implementation Plan: MG-1471 located line clash report

**Branch**: `feat/w1-g014-evaluation` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only analysis in mg_core: `lineClashes(song)` compares every overlapping note pair of two different pitched
parts, keeps clashes (1 or 11 semitones modulo 12, the `edit::isClash` definition), unison doublings and octave
doublings, and locates each at the first moment both sound (tick, bar, beat, section) with the start sections of both
notes and a boundary flag. `lineClashText` gives the one-line form per finding and the count line.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `Composition`, `TimeMap::tickToBar` / `ticksPerBeat`, `edit::isClash` (listen_context.h).
**Storage**: none.
**Testing**: `tests/analysis/line_clashes_check.cpp` (runner `mg_core_tests`) registered in
`tests/analysis/CMakeLists.txt` as `backlog.cap_0148.ac01_locate_line_clashe_across_section_bo`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: notes sorted per part and swept pairwise with an early stop on start time; fine for song sizes.
**Constraints**: Qt-free, read-only, deterministic.
**Scale/Scope**: ~140 lines, one header, one test program.

## Constitution Check

- Principle II: pass (pure function in mg_core).
- Principle V: pass (planted boundary clash, doublings, same-part and drum exclusions).
- Principle VI: pass (a located description; "clash" is a named interval class, not a quality verdict).

## Project Structure

```text
include/midigenesis/analysis/line_clashes.h   new
src/analysis/line_clashes.cpp                 new (globbed into mg_core)
tests/analysis/line_clashes_check.cpp         new
tests/analysis/CMakeLists.txt                 registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/line-clashes.md](contracts/line-clashes.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
