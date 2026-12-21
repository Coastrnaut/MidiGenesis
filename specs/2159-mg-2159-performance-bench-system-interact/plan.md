# Implementation Plan: Declared style picks the analysis profile

**Branch**: `feat/g-originality-perf` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2159-mg-2159-performance-bench-system-interact/spec.md`

## Summary

Extend the one shared Qt-free rule `analysis::chooseCompositeProfile` (src/analysis/analysis.cpp) with two steps after
the project preset: the declared style (`mgl.style` metadata, MG-1959), then the declared genre (`mgl.genre`, MG-1396).
A declaration selects only a catalogue profile (authored genre, preset or extra catalogue profile), never a `range-...`
profile or `industrial-v2`. A chosen declaration gives source `declared_style` and a note naming the key and value; a
declaration with no profile leaves the default and the note says so. Every caller (`midigenesis analyze`,
`studio analyze --composite`, studio best-of-n) already uses the rule, so they all change together.

## Technical Context

**Language/Version**: C++20 (MSVC record, GCC/Clang development)

**Primary Dependencies**: mg_core only (analysis)

**Storage**: none (reads composition metadata)

**Testing**: CTest through `mg_core_tests` (new `declared_profile_check` program)

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application plus CLI; change is in the Qt-free core library

**Performance Goals**: two map lookups more per analysis; no measurable cost

**Constraints**: mg_core links no Qt; explicit and project order unchanged; no CHART-read metric or CHART profile change
(decision 325); composite stays report-only

**Scale/Scope**: 1 function and its header comment, 1 test program, 1 CMake registration, 1 dropped-list row

## Constitution Check

- **I Native toolchains**: C++/CMake only. PASS.
- **II Local-first, deterministic core**: pure function of the song's metadata. PASS.
- **III Safe optional integrations**: no provider involved. PASS.
- **IV MIDI correctness**: notes untouched. PASS.
- **V Proportionate verification**: one planted check covering every AC scenario and edge case. PASS.
- **VI Honest quality, no unsupported claims**: the composite stays a labelled report with its source and note; no target. PASS.
- **VII Provenance and licence**: synthetic planted songs, no names. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2159-mg-2159-performance-bench-system-interact/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/profile-choice.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/analysis.h   # CompositeChoice comment (sources)
src/analysis/analysis.cpp                 # chooseCompositeProfile
tests/analysis/declared_profile_check.cpp # new planted check
tests/analysis/CMakeLists.txt             # backlog.cap_0527.ac01_choose_analysis_profile_declared_sty
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the new test
```

**Structure Decision**: change the shared rule in place; no new surface, no new option.

## Complexity Tracking

None.
