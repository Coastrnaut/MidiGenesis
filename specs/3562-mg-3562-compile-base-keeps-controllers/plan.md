# Implementation Plan: Compiling over a song names every controller it leaves out

**Branch**: `feat/mg-3562-3564-merge` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3562-mg-3562-compile-base-keeps-controllers/spec.md`

## Summary

At the end of a successful compile with a base song, compare the controller events of every kept, unlocked base track with those of the compiled track of the same name. Events that the compiled track does not have are grouped per controller and reported in one warning per track (`mgl.compile.base_controllers_dropped`). The compiled song is not changed. One new check program plants the case through the compile function and through `mgl compile --base`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new; `mg_core` (mgl compiler)
**Storage**: n/a (the compiled song is written as before)
**Testing**: new CTest check program `compile_base_controllers_check` in `mg_core_tests` (modes `function` and `commands`)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: library plus command line
**Performance Goals**: one pass over the base controllers; a sort per track; negligible beside the compile
**Constraints**: Qt-free core; the compiled song and its bytes stay the same (FR-006); deterministic text (FR-008)
**Scale/Scope**: one function in `src/mgl/compiler.cpp`, one check program, one CMake registration

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, deterministic core: no network, no Qt; the text depends only on the inputs. Pass.
- III. Modular engines: no engine change. Pass.
- IV. Verified MIDI correctness: the written MIDI is unchanged; the planted case compares the bytes. Pass.
- V. Proportionate verification: one planted case for each acceptance scenario, targeted tests. Pass.
- VI. Honest quality: the command now says what it leaves out instead of saying nothing. Pass.
- VII. Provenance and licence: no copied material; synthetic fixtures only. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3562-mg-3562-compile-base-keeps-controllers/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/compile-base-controllers.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mgl/compiler.cpp                                   # the comparison and the warning, after the score is validated
tests/core_standalone/compile_base_controllers_check.cpp  # planted case (function and commands)
tests/cli/CMakeLists.txt                               # registration: cli.compile_base_controllers_function / _commands
```

**Structure Decision**: the warning comes from the compile itself, so the command line, the studio editor and the MCP compile tool all show it without changes of their own.

## Complexity Tracking

No violations.
