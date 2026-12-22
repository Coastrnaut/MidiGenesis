# Implementation Plan: Owner preference loop: takes bound to order positions and a learned taste model (MG-2601)

**Branch**: `feat/r7-g135-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free mg_core module on top of the MG-632 preference loop: bind each take of a listening package to a factory
order position and emit a bound ranking with uncertainty intervals; learn a ridge taste model from the ranked takes'
strengths and feature vectors and predict new candidates with 95% prediction intervals.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (preference_loop.h, preference.h, core/json.h, core/result.h)
**Storage**: none; pure functions, no file access
**Testing**: Qt-free check program `taste_loop_check` (CTest `orchestration.taste_loop`) run by mg_core_tests
**Target Platform**: Windows x64 (Linux and macOS dev platforms unchanged)
**Project Type**: library module
**Performance Goals**: at most 32 takes and 16 features; solved by Gauss-Jordan on a matrix of at most 17 x 17
**Constraints**: no Qt, no network, no provider, no files written; MG-632 output unchanged
**Scale/Scope**: one header, one source, one check program

## Constitution Check

- Qt-free core: the module lives in src/analysis (mg_core) and includes no Qt header. PASS.
- Offline default, no provider, no spend: pure computation. PASS.
- Mocks never count as real models; synthetic data labelled: predictions carry the source provenance and
  `owner_listening` false. PASS.
- Stored projects replay unchanged: nothing stored; MG-632 functions untouched. PASS.
- Tests with planted faults and an independent oracle. PASS.

## Project Structure

```text
include/midigenesis/analysis/taste_loop.h          new
src/analysis/listening/taste_loop.cpp              new (globbed into mg_core)
tests/core_standalone/taste_loop_check.cpp         new
tests/core/CMakeLists.txt                          registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row
tests/resources/generated/reference/interfaces/interface-index.json   regenerated for the two schemas
```

**Structure Decision**: one module beside preference_loop.cpp in src/analysis/listening.

## Complexity Tracking

None.
