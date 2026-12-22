# Implementation Plan: MG-2413 Extends MG-267 Development metrics

**Branch**: `feat/r7-g059-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2413-mg-2413-extends-mg-267-development-metrics/spec.md`

## Summary

Three read-only views over the five MG-267 development metrics, added to mg_core analysis: a seed-sensitivity table over
labelled takes (AC-1, candidate chooser), a melodic/rhythmic novelty split (AC-2, variation report) and a refine shuffle
check against a deterministic shuffled copy (AC-3, refine change report). The views call the existing
`computeDevelopmentDescriptors` and the MG-267 melody-line rule; no metric registry row, metric value, CLI command,
schema literal or golden changes. One check program proves each AC and catches a planted MG-267-reverted state per AC.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang via the Linux and macOS presets)

**Primary Dependencies**: mg_core only (analysis module); no new dependency

**Storage**: N/A (in-memory, read-only)

**Testing**: CTest; one standalone check program run through `mg_core_tests` (tests `backlog.r8_140.ac01..ac03` and `backlog.r8_140.ac01_planted..ac03_planted`)

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: library (mg_core analysis)

**Performance Goals**: 64 takes of a 1,000-note melody in well under 1 s (linear in notes x takes; window search quadratic in windows, as MG-267)

**Constraints**: Qt-free, offline, deterministic (integer SplitMix64 shuffle); stored metric values replay unchanged

**Scale/Scope**: 2..64 takes; one header, one source file, one check program, one CMake block

## Constitution Check

- I Native toolchains: plain C++20, no platform code. PASS
- II Offline deterministic core: Qt-free, no network, fixed-seed integer shuffle. PASS
- III Modular engines: read-only analysis view; no generator or engine change. PASS
- IV MIDI correctness: no MIDI writing. PASS
- V Proportionate verification: one targeted check program with planted faults per AC. PASS
- VI Honest quality: descriptors and a control comparison only; no quality claim ("more development is not better"). PASS
- VII Provenance/privacy/license: no data, no copied music. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2413-mg-2413-extends-mg-267-development-metrics/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/development-views.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/development_views.h    # new: the three views
src/analysis/development_views.cpp                  # new (picked up by the analysis module glob)
tests/core_standalone/mg2413_development_views_check.cpp   # new check program
tests/core/CMakeLists.txt                           # one appended block registering the six tests
```

**Structure Decision**: a new analysis header and source beside MG-267's `metric_development.cpp`, so the MG-267 file and
its registered values are untouched.

## Complexity Tracking

None.
