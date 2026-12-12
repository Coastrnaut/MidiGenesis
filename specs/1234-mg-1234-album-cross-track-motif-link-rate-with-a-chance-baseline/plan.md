# Implementation Plan: Album cross-track motif link rate with a chance baseline

**Branch**: `feat/b1000-metrics-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1234-mg-1234-album-cross-track-motif-link-rate-with-a-chance-baseline/spec.md`

## Summary

`studio album links`: the pooled share of each song's held-out melodic figures that occur in another song of the
album, over all voice lines, compared with a seeded baseline in which every voice line has its steps shuffled.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux and macOS CI build the same sources)

**Primary Dependencies**: mg_core only for the measurement; the studio command reads the workspace album; no Qt, no network, no new library

**Storage**: N/A (computed on demand, nothing is saved)

**Testing**: CTest `core.album_links` (planted albums) and `cli.studio_album_links` (the real command with and without a bible,
refusals, repeat run). Under the build-1000 rules the tests are written and compiled; their run is deferred to the final
test run.

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library and command-line tools

**Performance Goals**: 200 draws, each a sort of the album's figures; seconds for an album of ten songs

**Constraints**: mg_core never links Qt; new floating-point maths uses the portable helpers; existing values, ids, order,
goldens and frozen records unchanged

**Scale/Scope**: one command, one report schema

## Constitution Check

- Principle I (platforms): portable C++, no platform seam. PASS.
- Qt-free core: the computation lives in `src/analysis` (mg_core), guarded by the configure-time link check. PASS.
- Offline default: no provider, no network, nothing stored. PASS.
- Measurements are diagnostics, not quality: stated in the output. PASS.
- Historical evidence preserved: nothing recorded is recomputed or rewritten. PASS.

Post-design re-check: the design below adds no violation. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1234-mg-1234-album-cross-track-motif-link-rate-with-a-chance-baseline/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/album-links.md
├── checklists/
├── tasks.md, analysis.md
└── evidence/
```

### Source Code (repository root)

```text
include/midigenesis/analysis/album_links.h   # options, report types, measurement, JSON
src/analysis/album/album_links.cpp
src/cli/studio/studio_album_links.cpp        # the command and its catalog entry
src/cli/studio/studio_core.h, studio_commands.cpp   # declaration and registration
tests/core_standalone/album_links_check.cpp, tests/core/CMakeLists.txt
tests/cli/studio_album_links.cmake, tests/cli/CMakeLists.txt
```

**Structure Decision**: same split as the motif map: measurement in the core, a thin command on top with the shared album helpers.

## Algorithm

1. Per song and voice line (same lines as the all-voice fingerprint): steps (interval, timing class) packed into a small
integer each; a figure is four consecutive steps packed into one 64-bit code. 2. Held-out test per figure: some motif's
steps contain the figure, or the figure contains some motif's whole step sequence. 3. Per song: sorted unique kept figures.
4. Figure counts over songs by sorting (code, song); linked = occurs in two or more songs; rate = linked / all, pooled.
5. Draw d: substream "draw-d"; shuffle the steps of each voice line; repeat 1-4. 6. Mean, nearest-rank 2.5% and 97.5%
points, verdict, difference. 7. The observed figures are cross-checked in the test against the public fingerprint.

## Complexity Tracking

No constitution violations.
