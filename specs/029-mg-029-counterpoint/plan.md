# Implementation Plan: MG-029 Counterpoint

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Bounded backtracking generator + checker.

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
| II Offline deterministic core | theory in mg_core, seeded RNG only | PASS |
| V Test-first evidence | red build log .autonomy/evidence/MG-021/red-phase-build.log (38 unresolved externals) then green | PASS |
| VI Honest claims | genre-neutral rules; exceptions labeled; no taste claims | PASS |
| VII Provenance | textbook theory, original code | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/theory/voice_counterpoint_instruments.cpp
tests/unit/test_theory.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
