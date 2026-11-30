# Implementation Plan: MG-001 Repository bootstrap

**Branch**: `main` (spec `001-mg-001-repository-bootstrap`) | **Date**: 2026-11-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/001-mg-001-repository-bootstrap/spec.md`

## Summary

Create the native build skeleton: a Qt-free static composition library (`mg_core`), a CLI
(`midigenesis`) linking only `mg_core`, a Qt service library (`mg_qtsupport`), a Qt Widgets studio
(`midigenesis_studio` over `mg_gui`), and CTest-registered tests (a Qt-free standalone check plus
QtTest suites and a headless studio startup test). Warnings are errors; Qt is discovered without
committed paths; a core-only configuration proves the boundary.

## Technical Context

**Language/Version**: C++20, MSVC 19.51 (Visual Studio 2026 Community 18.11.3), x64

**Primary Dependencies**: Qt 6.11.1 msvc2022_64 (Core, Gui, Widgets, Network, Multimedia, Sql, Test, Concurrent); CMake 4.4 (minimum 3.25)

**Storage**: N/A for this feature

**Testing**: CTest + QtTest; plain-C++ standalone check for the Qt-free configuration

**Target Platform**: Windows 11 x64

**Project Type**: library + CLI + desktop app

**Performance Goals**: full Debug build < 5 min on the reference host; test suite < 60 s

**Constraints**: offline build (no FetchContent/downloads), /W4 /WX, no personal paths, core without Qt

**Scale/Scope**: 4 deliverable kinds, ≥ 4 registered tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | VS 2026 generator, x64 enforced, MinGW Qt refused | PASS |
| II Offline deterministic core | `mg_core` links no Qt; `/Brepro` deterministic objects | PASS |
| III Modular/optional | Qt only in `mg_qtsupport`/`mg_gui`; no model runtimes | PASS |
| IV MIDI correctness | Out of scope here (MG-014+); smoke round trip only | N/A |
| V Test-first evidence | CTest suites; logs captured to `.autonomy/` | PASS |
| VI Honest claims | README states only verified build facts | PASS |
| VII Provenance/MIT | LICENSE untouched and installed; Qt dynamic (LGPL) | PASS |

Post-design re-check: PASS (no violations, Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/001-mg-001-repository-bootstrap/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cli.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
CMakeLists.txt, CMakePresets.json
cmake/{MidiGenesisCompilerFlags,MidiGenesisQt,MidiGenesisInstall}.cmake
include/midigenesis/{core,midi,qt}/*.h
src/CMakeLists.txt
src/{core,midi,theory,generators,analysis,evolution,export}/*.cpp   -> mg_core (no Qt)
src/cli/main.cpp                                                    -> midigenesis
src/qt/                                                             -> mg_qtsupport
src/gui/                                                            -> mg_gui + midigenesis_studio
tests/core_standalone/main.cpp, tests/unit/test_*.cpp, tests/qt/, tests/gui/
```

**Structure Decision**: single repository, module directories under `src/` mapped to CMake targets
as above; public headers under `include/midigenesis/`.

## Complexity Tracking

No violations.
