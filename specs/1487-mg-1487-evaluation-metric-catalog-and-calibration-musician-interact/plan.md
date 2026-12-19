# Implementation Plan: MG-1487 phrase-anchored interlock

**Branch**: `feat/g016-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only reading in mg_core: `phraseInterlock(song, firstBar, bars)` builds the MG-263 sixteenth grid of the song
(`detail::makeSixteenthGrid` with `rhythmSettingsFrom(song)`, exactly as the groove family does), keeps the onsets of
parts (tracks with positive-length notes) whose slot lies in the selected bars, names the busiest part there (ties:
earlier track), and gives (|union| - |busiest|) / (phrase slots - |busiest|) with every count, the fills per other part,
and the whole-song busiest part beside it. `phraseInterlockText` gives the one-line summary and one line per other part.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `detail::makeSixteenthGrid`, `detail::SixteenthGrid` (src/analysis/metric_families.h, included
read-only; the file is under the seam freeze and is not edited), `rhythmSettingsFrom` (metric_registry.h),
`TimeMap::tickToBar`, `Result<T>`.
**Storage**: none.
**Testing**: `tests/analysis/phrase_interlock_check.cpp` (runner `mg_core_tests`) registered in
`tests/analysis/CMakeLists.txt` as `core.metric.interlock_selected_phrase`; it compares the whole-range reading with
`groove.complementary_coverage` from `computeExtendedMetrics`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: one pass over the notes; sets of slots per part.
**Constraints**: Qt-free, read-only, deterministic; metric_groove.cpp, metric_families.h and every registered metric
unchanged (the locked CHART reads `groove.complementary_coverage`).
**Scale/Scope**: ~140 lines, one header, one test program.

## Constitution Check

- Principle II: pass (pure function in mg_core).
- Principle V: pass (planted song where the phrase's busiest part differs from the song's; equality with the
  registered whole-song value; unknown and refused cases).
- Principle VI: pass (a descriptor reading, not a quality verdict). No CHART input changes.
- Seam freeze (tests/r6/seams/seam_contract_frozen.cmake): pass; no frozen file is edited and the new file is an
  analysis source, not an engine or compiler source.

## Project Structure

```text
include/midigenesis/analysis/phrase_interlock.h   new
src/analysis/phrase_interlock.cpp                 new (globbed into mg_core)
tests/analysis/phrase_interlock_check.cpp         new
tests/analysis/CMakeLists.txt                     registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/phrase-interlock.md](contracts/phrase-interlock.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
