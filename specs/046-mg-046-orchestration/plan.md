# Implementation Plan: MG-046 Orchestration

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement lanes, findClashes, orchestrate, doubleTrack in src/generators/rhythm_arrangement.cpp.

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
| II Offline deterministic core | generators in mg_core; all randomness via RandomStream | PASS |
| V Test-first evidence | red log .autonomy/evidence/MG-031/red-phase-build.log (47 unresolved externals) then green 21/21 | PASS |
| VI Honest claims | rules are style heuristics, not quality guarantees | PASS |
| VII Provenance | original algorithms; Markov training limited to original/approved data | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/generators/rhythm_arrangement.cpp
include/midigenesis/generators/generators.h
tests/unit/test_generators.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
