# Implementation Plan: MG-085 Originality screening

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement fingerprint, ReferenceCorpus, screenOriginality.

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
| II Offline deterministic core | evaluation/evolution in mg_core, seeded | PASS |
| V Test-first evidence | red log .autonomy/evidence/MG-077/red-phase-build.log then green | PASS |
| VI Honest claims | metrics are explained estimates; no taste, legal or human-listening claims | PASS |
| VII Privacy | listening choices and preferences stay local | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/analysis/analysis.h
src/analysis/analysis.cpp
tests/unit/test_analysis.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
