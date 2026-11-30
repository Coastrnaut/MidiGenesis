# Implementation Plan: MG-070 Text2midi adapter

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Implement adapter spec and gate; docs/research/model-candidates.md.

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
| II Offline core | core works without any model; AI contracts are pure C++ with no network | PASS |
| III Safe optional integrations | loopback-only client, rights-gated adapters, no downloads | PASS |
| V Test-first evidence | red log .autonomy/evidence/MG-062/red-phase-build.log; mocks labelled as mocks | PASS |
| VI Honest claims | no real inference claimed; real-validation sub-gates tracked separately | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/qt/worker.h
src/qt/worker.cpp
tests/tools/mock_worker.cpp
docs/research/model-candidates.md
tests/qt/test_worker_host.cpp
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
