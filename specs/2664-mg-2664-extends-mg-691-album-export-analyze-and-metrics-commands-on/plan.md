# Implementation Plan: Album, export, analyze and metrics contracts (MG-2664, extends MG-691)

**Branch**: `feat/r7-g145-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2664-mg-2664-extends-mg-691-album-export-analyze-and-metrics-commands-on/spec.md`

## Summary

A test-only contract feature: one CTest script over the real `midigenesis_ws` proves the four residual asks of R8-391
(exact metric ids, audio confinement, key-flow and energy values of album check, read-only exports), each with a planted
fault that must be rejected. AC-1 stays proven by MG-691's `cli.r6_studio_analyze`. No product code changes unless a
check exposes a bug against MG-691's own contract.

## Technical Context

**Language/Version**: CMake script mode (3.25+), C++20 product unchanged

**Primary Dependencies**: `midigenesis_ws` (studio commands), the generated metric catalogue file

**Storage**: a temporary project folder under the test's WORK directory

**Testing**: CTest `cli.album_export_contracts`

**Target Platform**: Windows x64 (record), Linux, macOS CI

**Project Type**: CLI contract test

**Performance Goals**: under 10 minutes (TIMEOUT 900)

**Constraints**: offline, 0 USD, no provider, no change to stored songs, exports or defaults

**Scale/Scope**: 3 songs, 8 export runs, 4 refused formats

## Constitution Check

- I Native toolchains: CMake script. PASS
- II Offline deterministic core: no product change; offline runs only. PASS
- V Proportionate verification: one test, three planted faults. PASS
- VI Honest claims: proves values, not quality. PASS
- Studio 2.0 human control: album check is only read; the reorder is the person's explicit `album order` call in the test. PASS

Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2664-mg-2664-extends-mg-691-album-export-analyze-and-metrics-commands-on/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/album-export-contracts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/cli/studio/album_export/album_export_contracts.cmake   # new contract test
tests/cli/CMakeLists.txt                                     # registration beside cli.r6_studio_analyze
```

**Structure Decision**: the test sits beside the MG-691 tests in tests/cli/studio/album_export/.

## Complexity Tracking

None.
