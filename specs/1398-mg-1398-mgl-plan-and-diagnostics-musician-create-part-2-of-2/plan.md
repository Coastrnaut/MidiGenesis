# Implementation Plan: Decompile returns the plan the song was made from (MG-1398)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`mgl compile --project` and `mgl import --project` store the canonical plan text in the header line of the project file.
`mgl decompile` compiles that text with the stored seed and compares the two songs. Equal songs return the plan; any
difference returns the exact-note form.

## Technical Context

**Language/Version**: C++20, Qt-free core. **Dependencies**: none new.

**Constraints**: the song object is not touched, so no song hash or recorded output changes. The header field is written only
when there is a plan. Older readers ignore it.

**Testing**: command-line test `mgl.decompile.plan_level_roundtrip` (written, run deferred).

**Files**: include/midigenesis/core/project.h, src/core/project.cpp, include/midigenesis/mgl/decompiler.h,
src/mgl/decompiler.cpp, src/cli/mgl_cli.cpp, src/mgl/diagnostic_registry.cpp,
tests/cli/mgl_plan_level_roundtrip.cmake.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt, network and file access beyond projects | Pass |
| Nothing silent | Pass: an unused plan gives a warning |
| Recorded outputs change only with a stated version | Pass: no recorded project is made from a plan; checked by the deferred run |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| Keep the plan in the header | the song data and its hashes stay the same | a field in the song, which changes every song hash |
| Check by compiling again | proves that the plan still fits, whatever tool changed the notes | a hash of the notes, which can be stale |
| Whole song must be equal | a plan for half a song would be wrong without saying so | plan level per track |

## Phases

1. Project header. 2. Decompile. 3. Commands, test, guide.
