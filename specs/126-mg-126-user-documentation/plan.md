# Implementation Plan: MG-126 User documentation

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Write README and docs/guides/*, examples/, scripts/feature_evidence.py.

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
| V Test-first evidence | red evidence: none: documentation feature (command verification log in the agent report) | DIVERGENCE (documented) |
| VI Honest results | unperformed real checks recorded as pending/blocked | PASS |

Post-design re-check: PASS.

## Project Structure

```text
README.md
docs/guides/build.md
docs/guides/tutorial.md
docs/guides/engines.md
docs/guides/troubleshooting.md
docs/guides/feature-evidence.md
examples/README.md
scripts/feature_evidence.py
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
