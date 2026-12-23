# Implementation Plan: Theme bar count leaves out the upbeat (MG-1962)

**Branch**: `feat/r7-g050-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1962-mg-1962-mgl-plan-and-diagnostics-system-create-part-2-of-2/spec.md`

## Summary

The lint rule `lint.theme.bar_sum` adds a theme's upbeat (its PICKUP item, MG-1478) to its bars, so a correct theme with an
upbeat is warned. The rule is changed to accept a theme when either its length after the upbeat or its whole length is a
whole number of bars; otherwise a theme with an upbeat is warned with the length after the upbeat named. A theme without an
upbeat is handled exactly as before. The bar-line rule already counts the upbeat; the new test pins it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 3.25+

**Primary Dependencies**: mg_core (src/mgl, Qt-free)

**Storage**: N/A

**Testing**: CTest, one check program on mg_core (`mgl.lint_pickup`)

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: library (MGL lint) with CLI surface `midigenesis mgl validate --lint`

**Performance Goals**: no change (one more rational subtraction per theme)

**Constraints**: Qt-free core; grammar, parser, compiler and diagnostic codes unchanged; old outputs byte-identical for
themes without an upbeat

**Scale/Scope**: one function (checkThemeBars) and one test program

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first, deterministic core: lint is pure and Qt-free. PASS
- III Modular engines: no engine change. PASS
- IV Verified MIDI correctness: no note output changes (lint only). PASS
- V Proportionate verification: one targeted test with a planted fault. PASS
- VI Honest quality: lint warnings are hints, not quality scores; nothing claimed. PASS
- VII Provenance/privacy: no data, no provider. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1962-mg-1962-mgl-plan-and-diagnostics-system-create-part-2-of-2/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/lint-bar-sum.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mgl/lint.cpp                       # checkThemeBars: upbeat computed once, bar_sum counted after it
tests/mgl/lint_pickup_check.cpp        # new: mgl.lint_pickup
tests/mgl/CMakeLists.txt               # registers the program and the test
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # only if the core filter drops the test (it is mg_core: kept)
```

**Structure Decision**: the rule lives where both theme bar rules already live (lint.cpp); the test follows the
tests/mgl check-program pattern (mg_test_program on mg_core_tests, PASS_REGULAR_EXPRESSION "lint_pickup_check: OK").

## Complexity Tracking

None.
