# Implementation Plan: the chart writer never writes a zero-length note silently

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

At the end of building a chart, each lane's verbatim notes of length 0 are counted; a lane with any gets one song-level
warning `chart.write.zero_length_note` (lane, count, first tick). The writer's bytes do not change.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (mgl chart builder and diagnostic codes), no Qt
**Testing**: CTest `mgl.chart_zero_length_diagnostic` (mg_core_tests `chart_zero_length_check`); guards
`core.chart_empty_take`, `cli.chart_import*`
**Target Platform**: Windows x64 of record; Linux, macOS development | **Project Type**: library + CLI
**Constraints**: byte-identical exports; warning severity | **Scale/Scope**: chart_expand.cpp, chart_codes.cpp, one test

## Constitution Check

I-VII pass: C++ only; deterministic; confined to mg::chart; planted fixture; targeted tests; honest (no silent
zero-length note); synthetic test chart. Post-design unchanged.

## Project Structure

```text
src/mgl/chart_expand.cpp     # Builder::build: count zero-length verbatim notes per lane, remark()
src/mgl/chart_codes.cpp      # kExpand rule -> chart.write.zero_length_note, Warning
tests/mgl/chart_zero_length_check.cpp, tests/mgl/CMakeLists.txt
```

## Complexity Tracking

None.
