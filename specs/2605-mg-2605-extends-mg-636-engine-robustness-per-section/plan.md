# Implementation Plan: Fallback records keep the refusal stage and code

**Branch**: `feat/g-engines-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

One shared rule `gen::refusalStage(code)` (include/midigenesis/generators/engine_limits.h, src/generators/engine_limits.cpp)
returns "validation" for codes beginning `registry.` and "engine" otherwise. `EngineFallback` gains `stage`, set by
`runWithFallback` next to the kept code and message (so the song engine's report gets it too). The compiler's
`FamilyFallback` row (include/midigenesis/mgl/compiler.h) gains `stage`, filled from the record in src/mgl/compiler.cpp;
the announcement keeps `mgl.compile.engine_fallback` and its text. No serializer changes. Contract:
[contracts/fallback-record.md](contracts/fallback-record.md).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` engine limits, MGL compiler | **Storage**: none |
**Testing**: `fallback_stage_check` (CTest `backlog.r8_332.ac01_validation_and_compiler_codes_separate`,
tests/core/CMakeLists.txt next to core.engine_robustness, pass text `fallback_stage_check: OK`, timeout 300) plus
`core.engine_robustness` | **Target Platform**: Windows x64 of record, Linux and macOS dev | **Project Type**: library |
**Constraints**: text, JSON and notes byte-identical; Qt-free | **Scale/Scope**: two structs, one rule, one compiler line

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass |
| III. Modular engines | Pass: no engine output change |
| IV. MIDI correctness | Pass: notes unchanged |
| V. Proportionate verification | Pass: one check plus the MG-636 check |
| VI. Honest claims | Pass: fallbacks stay announced; the record now keeps why |
| VII. Provenance | Pass |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/engine_limits.h   refusalStage, EngineFallback.stage
src/generators/engine_limits.cpp                 rule, set in runWithFallback
include/midigenesis/mgl/compiler.h               FamilyFallback.stage
src/mgl/compiler.cpp                             fill the row
tests/core_standalone/fallback_stage_check.cpp   new check
tests/core/CMakeLists.txt                        registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   row if outside the core filter
```

## Complexity Tracking

None.
