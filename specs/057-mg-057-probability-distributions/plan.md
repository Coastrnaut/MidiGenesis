# Implementation Plan: MG-057 Probability distributions

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement weightedIndex, sampleDistribution, zipf, constrainedWalk, pinkNoise.

## Technical Context

**Language/Version**: C++20 / MSVC 19.51; CMake 4.4 (min 3.25)

**Primary Dependencies**: Qt 6.11.1 msvc2022_64 only where stated; mg_core uses STL only

**Storage**: N/A

**Testing**: CTest + QtTest

**Target Platform**: Windows 11 x64

**Project Type**: library + CLI + desktop app

**Performance Goals**: gate runtime under 10 minutes on the reference host

**Constraints**: offline, no personal paths, no unapproved downloads, deterministic where applicable

**Scale/Scope**: single feature increment

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Offline deterministic core | all engines in mg_core with seeded streams | PASS |
| V Test-first evidence | red log .autonomy/evidence/MG-051/red-phase-build.log then green | PASS |
| VI Honest claims | mathematical mappings are musical heuristics; no quality claims | PASS |
| VII Provenance | historic mathematics and literature methods, original code; references in provenance fields | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/generators/math_engines.cpp
include/midigenesis/generators/math.h
tests/unit/test_math.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
