# Implementation Plan: MG-121 Command line

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement the CLI commands.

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
| I Native Windows | Qt 6 Widgets on MSVC x64; offscreen QtTest | PASS |
| II Offline core | GUI and CLI call mg_core; mg_core links no Qt | PASS |
| V Test-first evidence | red evidence: .autonomy/evidence/MG-121/red-phase-ctest.log | PASS |
| VI Honest results | mocks labelled; no network objects; manual checks reported as pending | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/cli/main.cpp
tests/fixtures/cli_batch.json
tests/CMakeLists.txt
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
