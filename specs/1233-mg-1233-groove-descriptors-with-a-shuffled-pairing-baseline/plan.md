# Implementation Plan: Groove descriptors with a shuffled-pairing baseline

**Branch**: `feat/b1000-metrics-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1233-mg-1233-groove-descriptors-with-a-shuffled-pairing-baseline/spec.md`

## Summary

Report each groove descriptor with a seeded chance baseline (parts paired at random) and the documented style range.
Printed by `studio analyze --all --json` as `groove_baseline`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux and macOS CI build the same sources)

**Primary Dependencies**: mg_core only (the studio command only prints the block); no Qt, no network, no new library

**Storage**: N/A (computed on demand, nothing is saved)

**Testing**: CTest `core.groove_baseline` (known answers) and `cli.studio_analyze_reports`. Under the build-1000 rules the tests are written and compiled; their run is deferred to the final
test run.

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library and command-line tools

**Performance Goals**: 200 recomputations of the five descriptors; about a second for a song of a few thousand notes

**Constraints**: mg_core never links Qt; new floating-point maths uses the portable helpers; existing values, ids, order,
goldens and frozen records unchanged

**Scale/Scope**: one report block with five entries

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
specs/1233-mg-1233-groove-descriptors-with-a-shuffled-pairing-baseline/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/groove-baseline.md
├── checklists/
├── tasks.md, analysis.md
└── evidence/
```

### Source Code (repository root)

```text
include/midigenesis/analysis/groove_baseline.h   # options, report types, computation, JSON
src/analysis/groove_baseline.cpp
src/cli/studio/studio_album_export.cpp           # analyze --all prints the block; output schema entry
tests/core_standalone/groove_baseline_check.cpp, tests/core/CMakeLists.txt
tests/cli/studio_analyze_reports.cmake, tests/cli/CMakeLists.txt   # shared with MG-1264 and MG-1270
```

**Structure Decision**: the descriptors are called as they are; the new unit only builds shuffled songs and summarises.

## Algorithm

1. Observed values from the public groove descriptor call with the song's rhythm settings. 2. Parts: tracks with a
note of positive duration. Bars 0..last bar with an onset, grouped by meter. 3. Draw d uses the substream "draw-d" of the
seed. Part 0 unchanged. For every other part: per meter group a random permutation of its bars; per bar a random rotation
of k sixteenths, 0 <= k < sixteenths in the bar; onset = bar start + (offset + k * sixteenth) mod bar length. 4. Descriptors
of the shuffled song; unknown ones are not counted. 5. Mean, nearest-rank 2.5% and 97.5% points and share of draws >=
value. 6. Style range from the existing table.

## Complexity Tracking

No constitution violations.
