# Implementation Plan: MG-002 Native toolchain

**Branch**: `main` | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

## Summary

Add scripts/preflight.ps1 (vswhere-based discovery to JSON), factor the Qt ABI policy into cmake/MidiGenesisAbiCheck.cmake with a cmake -P test, add a repo hygiene test for personal paths, and a VS 2022 preset.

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
scripts/preflight.ps1
cmake/MidiGenesisAbiCheck.cmake
cmake/MidiGenesisQt.cmake
tests/cmake/abi_check_test.cmake
tests/cmake/repo_hygiene_test.cmake
CMakePresets.json (windows-msvc-vs2022*)
```

**Structure Decision**: extends the existing module layout; no new top-level projects

## Complexity Tracking

No violations.
