# Implementation Plan: MG-2949 Every canon form named after MG-229 is proved by its own oracle

**Branch**: `feat/g-engines-7` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2949-mg-2949-additions-mg-229-eng/spec.md`

## Summary

A test-only feature. One new Qt test, `test_canon_coverage` (tests/unit/test_canon_coverage.cpp, picked up by the
`tests/unit/test_*.cpp` glob in tests/qt/CMakeLists.txt, run by mg_qt_tests), holds the coverage table of the nine forms
of AC-1, checks their registration, and adds relationship oracles for canon_at_octave, mirror_canon and crab_canon with
planted negatives. The six MG-230 forms stay proved by test_canonic_forms. No product code or CMake change.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core (generator registry, theory), Qt6::Test (test runner only)

**Storage**: none

**Testing**: CTest test `test_canon_coverage`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: the test runs in well under 60 s in Release (60 strategy runs plus negatives)

**Constraints**: no change to src/, include/, CMake, fixtures or goldens; core stays Qt-free (the test links Qt, the core does not)

**Scale/Scope**: one test file of about 200 lines

## Constitution Check

- I. Native toolchains: built with the existing presets; no new tool. PASS
- II. Offline, deterministic core: the test runs seeded strategies offline; no core change. PASS
- III. Modular engines: reads the public registry only. PASS
- IV. Verified MIDI correctness: oracles are written independently of the generator code (the transformation is re-derived
  from the strategy descriptions, not by calling the generator's helpers). PASS
- V. Proportionate verification: one targeted test with planted negatives. PASS
- VI. Honest quality: the test proves form relationships only, no musical quality claim. PASS
- VII. Provenance and licence: no copied music; the forms are original implementations. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2949-mg-2949-additions-mg-229-eng/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/coverage-table.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/unit/test_canon_coverage.cpp   (new)
```

**Structure Decision**: a new test file beside test_canonic_forms; the glob registers it, so no CMake file changes.

## Complexity Tracking

None.
