# Implementation Plan: MG-012 Note and track model

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Score types in include/midigenesis/core/score.h; validation in validate.h.

## Technical Context

**Language/Version**: C++20 / MSVC 19.51; CMake 4.4 (min 3.25)

**Primary Dependencies**: none (STL only); QtTest for tests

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
| II Offline deterministic core | mg_core STL-only, integer ticks | PASS |
| IV Verified MIDI correctness | independent byte-level checks, negative fixtures | PASS |
| V Test-first evidence | QtTest suites + gate logs | PASS (backfill: tests and code landed together in e690778) |
| VII Provenance | original code, MIT | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/core/score.h
src/core/score.cpp
src/core/validate.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
