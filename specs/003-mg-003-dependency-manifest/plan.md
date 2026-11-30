# Implementation Plan: MG-003 Dependency manifest

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Create docs/licenses/dependencies.json; enforce no-network builds via the hygiene test; reuse the MG-002 ABI policy for mismatch refusal.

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
| I Native toolchain | MSVC x64 + CMake presets only | PASS |
| II Offline core | no network or Qt in core | PASS |
| V Evidence | gate logs + hashes in .autonomy/evidence | PASS |
| VII Provenance/MIT | LICENSE unchanged | PASS |

Post-design re-check: PASS.

## Project Structure

```text
docs/licenses/dependencies.json
tests/cmake/repo_hygiene_test.cmake
cmake/MidiGenesisAbiCheck.cmake
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
