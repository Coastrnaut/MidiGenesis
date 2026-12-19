# Implementation Plan: Theme search across transforms and roles

**Branch**: `feat/g015-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1480-mg-1480-evaluation-melody-and-motif-musician-interact-part-5/spec.md`

## Summary

New Qt-free module `analysis::searchTheme(song, theme, options)` (theme_search.h/.cpp). It runs the unchanged MG-687
`searchMotifAllVoices` twice: on the theme and on its inversion (pitch' = 2·p0 − p, same onsets and durations, kept in
0..127 by octave shifts of the whole inverted theme). It merges the hits, labels the family (`direct`/`inverted`) and type
(`inverted` / `inverted_<type>` for inverted hits), drops inverted duplicates at a direct hit's place, clears the source
flag on inverted hits, adds each hit's track role, orders the hits and writes a `midigenesis.theme_search_report.v1` JSON.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core: motif_search.h (MG-687), development_detector.h (MG-680), core Json, roleName

**Storage**: none

**Testing**: program `theme_search_check`, test `core.theme_search.transforms_and_roles`

**Target Platform**: Windows x64 of record

**Project Type**: native library

**Performance Goals**: two all-voices searches (twice MG-687's cost)

**Constraints**: MG-680/687 unchanged; deterministic; Qt-free

**Scale/Scope**: 1 header, 1 source, 1 test, CMake source list entry

## Constitution Check

- I. Native C++/CMake. PASS
- II. Offline, deterministic, Qt-free core. PASS
- III. Modular: composes existing detectors without changing them. PASS
- IV. MIDI correctness: read-only analysis. PASS
- V. Proportionate verification: planted-case program test incl. a negative (unrelated line) and the MG-680-only fail case. PASS
- VI. Honest claims: reports matches by fixed thresholds, no quality claim. PASS
- VII. Provenance: invented fixture notes only. PASS

Post-design: PASS.

## Project Structure

```text
include/midigenesis/analysis/theme_search.h
src/analysis/theme_search.cpp
src/CMakeLists.txt                       # add the source to mg_core
tests/core_standalone/theme_search_check.cpp
tests/generators/CMakeLists.txt          # registration (beside the other melody/motif tests)
```

**Structure Decision**: a thin composing module, so MG-680/687 reports stay byte-identical.

## Complexity Tracking

No violations.
