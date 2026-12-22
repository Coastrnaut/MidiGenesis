# Implementation Plan: Plan values in completion and repairs for conflicts

**Branch**: `feat/g-musician-tools` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1412-mg-1412-mgl-plan-and-diagnostics-musician-present-part-2-of-2/spec.md`

## Summary

A Qt-free reader, `planValuesAt`, finds out from the tokens around the caret whether a bar number or a duration belongs
there and which values exist (the bars of the section, patch, harmony or song; whole-tick durations that fit). The editor's
`completeAt` offers these values and puts the roles the plan already uses first. Four new fixers in the MG-750 fix-it set
remove the later of two conflicting items (a repeated block item, a repeated section override or controller curve, a second
MODULATE at one bar) or rename a phrase that has a theme's name. A conflict repair is offered only when the plan reads with
fewer syntax errors after it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MGL lexer and parser, MG-750 fix-its, editor completion (MG-162)

**Storage**: none

**Testing**: CTest `gui.mgl_editor.context_completion` (studio, offscreen), `mgl.validate.conflict_repair_validates` (Qt-free),
and the MG-750 suites `core.r6_mgl_fixits` and `core.r6_mgl_fixits_no_new_errors` with the four new codes

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: completion answers within the time of a key press on a 2,000-line plan (one lexing pass)

**Constraints**: mg_core links no Qt; diagnostics' codes, messages and order stay as they are; JSON plans get no text repair

**Scale/Scope**: up to 200 offered values; seven conflict kinds with a repair

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: the same text gives the same values and repairs. PASS.
- **III Modular engines, safe optional integrations**: the reader and the fixers live in the core; the editor only shows. PASS.
- **IV MIDI correctness**: completion and repairs change no score; a repair is applied only by the musician. PASS.
- **V Proportionate, honest verification**: every offered value and every applied repair is validated; planted values and
  repairs fail. PASS.
- **VI No unsupported claims**: none. PASS.
- **VII Provenance and privacy**: offline; nothing is sent. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/plan_values.h, src/mgl/plan_values.cpp   # bars and durations at the caret
include/midigenesis/mgl/editor.h, src/mgl/editor.cpp              # completion uses them; declared roles first
src/mgl/fixits.cpp                                                # four new fixers, conflict repairs checked
tests/gui/test_mgl_editor.cpp, tests/qt/CMakeLists.txt            # gui.mgl_editor.context_completion
tests/core_standalone/mgl_conflict_repair_check.cpp, tests/core/CMakeLists.txt  # mgl.validate.conflict_repair_validates
tests/r6/mgl/fixits/fixit_seeds.h, results.json                   # the seeded set gains the four codes
```

**Structure Decision**: extend the existing editor support and fix-it modules; no new window or command.
