# Implementation Plan: Intentional same-register blend (MG-2396)

**Branch**: `feat/r7-g135-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A read-only register blend diagnosis in Qt-free `mg_core`: find cross-track register collisions with the rule of the metric
`arrangement.register_collisions`, group them per track pair and bar, and mark the ones a declaration covers as an
intentional blend. JSON `mg.register_blend_diagnosis/1` plus text lines. The metric and MG-246 strategies are untouched.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (`core/score.h`, `core/json.h`, `core/result.h`, `TimeMap::tickToBar`)
**Storage**: none
**Testing**: `mg_core_tests` check program `register_blend_check`, CTest `orchestration.register_blend`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library function in mg_core
**Performance Goals**: pairwise note scan per track pair, as the metric; planted songs are small
**Constraints**: no Qt, no network, no provider, read only
**Scale/Scope**: one header, one source file, one check program

## Constitution Check

- Qt-free core: PASS (mg_core only).
- Offline default: PASS (no network, no provider).
- Preserve fixtures: PASS (no metric, golden or strategy change; old route equals the metric's count).
- Transactional changes / locks: N/A (read only).
- MIT, no imitation: PASS.

## Project Structure

```text
include/midigenesis/orchestration/register_blend.h     (new)
src/orchestration/register_blend.cpp                   (new)
tests/core_standalone/register_blend_check.cpp         (new)
tests/core/CMakeLists.txt                              (registration)
tests/governance/gate_core_step/core-step-dropped-tests.tsv (row)
tests/resources/generated/reference/interfaces/interface-index.json (regenerated)
```

**Structure Decision**: orchestration subsystem (this slot's area); analysis.cpp is read, not edited, so the metric stays
byte-identical.

## Complexity Tracking

None.
