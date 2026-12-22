# Implementation Plan: Seam row attribution (MG-3356)

**Branch**: `feat/r7-g004-studio-cli` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The seam-table rows (`studio lab seam-table`, schema mg.seam_table/1) gain six attribution fields: the from/to tracks of the pitch jump with an attribution status, the track whose density moved most with its signed change, and the bars to audition. They are computed in the row builder from the realised score and its SMF view; no seam metric changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (analysis, midi); Qt-free
**Storage**: none (JSON on stdout of the existing command)
**Testing**: CTest; mg_core_tests driver `r7_seam_table_check` gains mode `attribution` and two planted modes
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: library + CLI
**Performance Goals**: one extra pass over the melody line and the SMF notes per boundary (negligible)
**Constraints**: frozen files `src/analysis/metric_seam.cpp`, `include/midigenesis/analysis/seam_metrics.h` and the other governance.r6_seam_contract_frozen files are not edited; existing record and row fields keep their values
**Scale/Scope**: one source file (`src/analysis/seam_table.cpp`), one test file, one CMake file, one contract note

## Constitution Check

- Qt-free core: yes, mg_core only.
- Offline, no provider: yes.
- No golden change: existing fields unchanged; oracle comparisons are field-by-field, so added row keys do not change them (checked by running core.r7_seam_table*, cli.r7_seam_table and the seam section-end tests).
- No new Python, no new schema id (fields added to mg.seam_table/1 rows, described in the contract).
Gate: PASS (pre and post design).

## Project Structure

```text
src/analysis/seam_table.cpp                          # boundaryRows takes the score; new attribution fields
tests/cli/studio/analyze_outputs/seam_table_check.cpp # mode attribution, planted-swap, planted-guess
tests/cli/studio/analyze_outputs/analysis_outputs.cmake  # backlog.mg3356.* registrations
specs/3356-.../contracts/seam-row-attribution.md
```

**Structure Decision**: extend the existing row builder; the frozen seam report is only read.

## Complexity Tracking

None.
