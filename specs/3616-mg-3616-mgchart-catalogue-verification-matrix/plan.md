# Implementation Plan: MG-3616 · F09 Catalogue verification matrix

**Branch**: `speckit/f-catalogue-b` (built on `feat/f04-f09-catalogue`) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3616-mg-3616-mgchart-catalogue-verification-matrix/spec.md`

## Summary

`catalog_verify_tool matrix ROOT [--write]` (ctest catalog.f09_matrix) runs every registered strategy forward,
reverse and on four threads, compares each with tests/catalog/fixtures.json, sweeps eleven synthetic edge contexts,
matches throws and output defects against tests/catalog/verification-exceptions.json and writes or checks the
committed tests/catalog/verification-matrix.json. `catalog_verify_tool defects` (catalog.f05_defect_regressions)
reproduces the F05 fixes. Built and gated in 20261217T051341Z. Remaining from the clarifications: a per-entry
`status`, a top-level `scope` statement and printed status counts (schema stays version 1: added fields only, readers
ignore unknown fields as in F10).

## Technical Context

**Language/Version**: C++20, Qt-free core
**Primary Dependencies**: mg_core generator registry, catalogue fixture input, core JSON
**Storage**: committed JSON files under tests/catalog
**Testing**: CTest catalog.f09_matrix (900 s), catalog.f05_defect_regressions (120 s)
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: test tool over a native library
**Performance Goals**: inside the 900 s ctest timeout (292 ids x (4 runs + 11 contexts))
**Constraints**: deterministic, synthetic inputs, generator output unchanged
**Scale/Scope**: 292 ids, 11 edge contexts, 3,212 edge runs

## Constitution Check

| Principle | Verdict |
|---|---|
| I Native toolchains | Pass: C++/CTest only. |
| II Offline, deterministic core | Pass: Qt-free, fixed seed, threads only compare outputs. |
| III Modular engines | Pass: no engine change. |
| IV Verified MIDI correctness | Pass: output contract (pitch, velocity, duration, onset window) checked per edge run. |
| V Proportionate verification | Pass: one matrix test plus the defect regressions. |
| VI Honest quality | Pass: refusals and gaps are recorded, not hidden; scope statement denies quality claims. |
| VII Provenance and privacy | Pass: no private data. |

Post-design re-check: unchanged.

## Project Structure

```text
specs/3616-mg-3616-mgchart-catalogue-verification-matrix/  spec, plan, research, data-model, quickstart, tasks, contracts/, checklists/
tests/tools/catalog_verify_tool.cpp        matrix(), defects(), edgeCases(), outputViolation()
tests/catalog/verification-matrix.json     committed matrix (derived)
tests/catalog/verification-exceptions.json declared exceptions (empty after the F05 fixes)
tests/catalog/fixtures.json                committed fixture fingerprints (read only)
tests/catalog/CMakeLists.txt               catalog.f09_matrix, catalog.f05_defect_regressions
```

**Structure Decision**: same tool as MG-3615 and MG-3613; matrix rows link those tests by name.

## Complexity Tracking

None.
