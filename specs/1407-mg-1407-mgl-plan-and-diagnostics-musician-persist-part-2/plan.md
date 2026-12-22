# Implementation Plan: Name the offending item in failure reports (MG-1407, AC-2)

**Branch**: `feat/r7-g049-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Each grammar fuzz finding gains two fields set where it is made: `code` = `mgl.fuzz.<kind>` and `name` = the
offending item (diagnostic code, mutation class, stability variant, the case's production, or `harness`). The report
JSON writes them beside `kind`, `stage`, `case` and `detail`. A small comparison helper gives the (code, name) set of a
report, so a test can show two seeds give the same set for one planted fault.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (src/mgl/grammar_fuzz.cpp, include/midigenesis/mgl/grammar_fuzz.h)
**Storage**: N/A (the report JSON)
**Testing**: CTest; new core program `diagnostic_stable_id_name_mg1407_check` registered as
`core.diagnostic.stable_id_and_name`; existing fuzz tests re-run (`core.r6_mgl_grammar_fuzz`, `cli.r6_mgl_fuzz_modes`-style)
**Target Platform**: Windows x64 (Linux/macOS build the same core)
**Project Type**: library
**Performance Goals**: none (two strings per finding)
**Constraints**: Qt-free core, offline, deterministic; a report without findings is byte-identical
**Scale/Scope**: about 50 lines in 2 files, one test program

## Constitution Check

- Qt-free core: src/mgl is mg_core. PASS
- Offline, no provider. PASS
- Determinism and provenance: added fields only; reports without findings unchanged (recorded report hashes stay). PASS
- Diagnostic codes never renamed or reused: `mgl.fuzz.*` are new report codes, the kinds stay. PASS
- Spec Kit workflow: this folder. PASS

Re-check after design: unchanged, PASS.

## Project Structure

```text
include/midigenesis/mgl/grammar_fuzz.h   GrammarFuzzFinding gains code, name; findingIdentities(report)
src/mgl/grammar_fuzz.cpp                 every finding site sets code and name; reportJson writes them
tests/r6/mgl/fuzz/diagnostic_stable_id_name_mg1407_check.cpp, tests/r6/... CMakeLists (registration)
```

**Structure Decision**: extend the existing finding struct; no new module.

## Complexity Tracking

None.
