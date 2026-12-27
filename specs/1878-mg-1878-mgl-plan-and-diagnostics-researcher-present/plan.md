# Implementation Plan: Brief adherence by constraint load

**Branch**: `feat/r7-g050-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A pure reader `adherenceByConstraintLoadJson(reports)` in the mg_core adherence unit takes many MG-668 instrument
reports (`midigenesis.adherence_instrument/1`) and returns `midigenesis.adherence_load/1`: one row per constraint load
(the number of given fields of the report's `plan_vs_brief`, else of its `score_vs_plan`) with songs, given, passed,
songs all passed and the rate, plus totals, the per-song part and load, skipped positions and a descriptive note.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core analysis (adherence instrument), core JSON
**Storage**: none
**Testing**: CTest, Qt-free mg_core_tests program in tests/core_standalone, registered in tests/adherence.cmake
**Target Platform**: Windows x64 primary; Linux and macOS development
**Project Type**: library
**Performance Goals**: linear in the number of fields
**Constraints**: Qt-free, read-only, deterministic (std::map ordering), offline
**Scale/Scope**: about 80 lines of product code, one test

## Constitution Check

- Qt-free core: analysis unit only. PASS
- Offline, no spend, no provider. PASS
- Honest claims: the rate is descriptive, the note says so; no verdict changes. PASS
- New schema literal: the interface index is regenerated. PASS

## Project Structure

```text
include/midigenesis/analysis/brief_adherence.h    # kAdherenceLoadSchema, adherenceByConstraintLoadJson
src/analysis/adherence/adherence_load.cpp         # the reader (picked up by the src glob)
tests/core_standalone/adherence_load_check.cpp    # backlog.cap_0352.ac01_show_brief_adherence_constraint_load
tests/adherence.cmake                             # registration
```

**Structure Decision**: next to the MG-2632 baseline reader, which reads the same report fields.

## Complexity Tracking

None.
