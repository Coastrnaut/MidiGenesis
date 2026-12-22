# Implementation Plan: MG-2871 Truncation diagnosis and delivery outcomes per role

**Branch**: `feat/r7-g008-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free unit in mg_core's orchestration layer turns synthetic role-reply facts (counts and codes, never text) into one
diagnosis per reply, a batch report per brief, a lineage count, a fallback supply record and ordered stage lines with the
reasoning share. It sits beside MG-1141's role outcomes and MG-2826's role run report and changes neither; wiring it into the
run records is a split.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (core/json.h)
**Storage**: none
**Testing**: CTest, Qt-free check program in mg_core_tests (modes reply, batch, stages)
**Target Platform**: Windows x64 (no platform code)
**Project Type**: desktop application library (mg_core)
**Performance Goals**: n/a (tens of replies)
**Constraints**: Qt-free; no network; no reply text, key or account detail in outputs
**Scale/Scope**: one header, one source, one check program, three CTests

## Constitution Check

- Qt-free core: PASS (mg_core, no Qt include).
- Offline default, no silent fallback: the fallback record states what the fallback supplied; nothing is sent. PASS.
- Mocks never count as real models: the identity is `unknown` unless named; the record never claims a model. PASS.
- Spec Kit for an MG id: this folder. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/truncation_diagnosis.h   # new
src/orchestration/truncation_diagnosis.cpp                  # new
tests/core_standalone/mg2871_truncation_diagnosis_check.cpp # new: modes reply, batch, stages; planted wrong diagnoses
tests/privacy_provider_r7.cmake                             # register backlog.mg2871.ac01..ac03
tests/governance/gate_core_step/core-step-dropped-tests.tsv # three rows
```

**Structure Decision**: same pattern as MG-2983/MG-2519/MG-2576 in this group.

## Complexity Tracking

None.

## Splits (not in this id)

1. Wiring into the aisong and real_validation run records and result.json (src/cli, tests/tools).
2. The window display of the stage lines (src/gui, slot 8).
3. Preserving brief and seed history and draft variants (song workspace, slot 7).
4. Planning by section or role with user control and separate caps.
5. The audible-difference comparison at a fixed input room (evaluation, slot 4).
6. Provider identity limits per replay captured by the replay tool.
