# Implementation Plan: MG-128 End-to-end hybrid composition

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Record blocked status with fallback evidence.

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
| I Native Windows | MSVC x64 + Qt 6 only; no WSL/MinGW | PASS |
| II Offline core | mg_core Qt-free; no network | PASS |
| V Test-first evidence | red evidence: none: no new code | DIVERGENCE (documented) |
| VI Honest results | unperformed real checks recorded as pending/blocked | PASS |

Post-design re-check: PASS.

## Project Structure

```text
models/manifests/candidates.json
tests/qt/test_llm_client.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
