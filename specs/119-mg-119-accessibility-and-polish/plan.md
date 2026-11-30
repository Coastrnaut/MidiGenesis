# Implementation Plan: MG-119 Accessibility and polish

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement accessibility names, focus policies, contrast and motion options.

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
| V Test-first evidence | red evidence: none: GUI test written after the widget code (test-first divergence recorded in the ledger) | DIVERGENCE (tests after code; documented) |
| VI Honest results | mocks labelled; no network objects; manual checks reported as pending | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/gui/mainwindow.h
src/gui/mainwindow.cpp
src/gui/editors.h
src/gui/editors.cpp
src/gui/panels.h
src/gui/panels.cpp
tests/gui/test_studio.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
