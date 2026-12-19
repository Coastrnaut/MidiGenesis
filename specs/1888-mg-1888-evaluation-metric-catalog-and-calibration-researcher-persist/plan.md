# Implementation Plan: MG-1888 richer synthetic calibration set

**Branch**: `feat/g017-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Add `richCalibrationSet()` beside `syntheticCalibrationSet()` in the Qt-free analysis module: every original piece plus
fixed-rule variants of it (density, loudness, length, timing, contour, ending), each taking its source piece's split.
Move the MG-627 degenerate rule into the analysis module (`degenerateBand`) together with one function that returns the
fit a reader should show (`styleFit`: calibrated, or advisory when the band is degenerate), and make the MCP evaluation
tools read a profile fitted on the richer set through it. The original set, `calibrateMetrics`, the metric registry and
every other reader stay unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang through the same code).
**Primary Dependencies**: `calibrateMetrics`, `interpretCalibrated`, `interpretMetric`, `computeSymbolicMetrics`.
**Storage**: none.
**Testing**: new `tests/core_standalone/calibration_degenerate_check.cpp` (runner mg_core_tests) registered in
`tests/evaluation/CMakeLists.txt` as `evaluation.calibration_degenerate_bands`; the MG-627 MCP check
`core.mcp_usability_standalone` keeps its end-to-end flag check, with its two named pop_rock expectations read from the
profile instead of fixed.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library + MCP tool.
**Performance Goals**: the richer profile is fitted once per process (static, as today).
**Constraints**: Qt-free; no metric computation changes; original set bytes unchanged; CHART untouched.
**Scale/Scope**: ~120 lines core, ~10 lines MCP, one test.

## Constitution Check

- Principle II (offline, deterministic core): pass.
- Principle V (verification): pass (per-style counts of both sets, flag equivalence over every band and piece).
- Principle VI (no fabricated evidence): pass (bands still describe synthetic pieces; provenance says so).
- CHART lock / research boundaries: pass (no metric value, CHART input or chart2 rule changes).

## Project Structure

```text
include/midigenesis/analysis/calibration.h       richCalibrationSet, degenerateBand, StyleFit, styleFit
src/analysis/calibration.cpp                     implementation
src/mcp/tools/evaluation_tools.cpp               profile from richCalibrationSet; fit via styleFit
tests/core_standalone/calibration_degenerate_check.cpp  new
tests/core_standalone/mcp_usability_check.cpp    named pop_rock expectations from the profile
tests/evaluation/CMakeLists.txt                  registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/calibration-v2.md](contracts/calibration-v2.md),
[quickstart.md](quickstart.md). Post-design constitution re-check: unchanged, pass.
