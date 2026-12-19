# Implementation Plan: No-op chart edits keep the file; register overlap note (MG-3752)

**Branch**: `feat/mg-3748-3752-cli-chart-ux` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

In `cmdChartWrite` (chart-write and chart-morph), after the core returns: when `added` and `removed` are both empty,
replace the result's source with the parent bytes and mark it unchanged; otherwise compile parent and result to
scores and report new per-bar pitch-range overlaps between the edited lane and every other pitched lane.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `chart::compileChart`, `chart::toComposition`, the
score's time map (`tickToBar`), `sha256Hex` | **Testing**: `tests/cli/write_noop_overlap.cmake` (`cli.write_noop_overlap`)
**Target Platform**: Windows x64; Linux/macOS dev | **Project Type**: CLI
**Constraints**: core unchanged (Qt-free untouched); exit codes unchanged; `chart_write.cmake` expectations kept
(`replaced`, idempotent replay, MIDI identity of a preserved edge extract)

## Constitution Check

- Qt-free core: no core change. PASS.
- Locks, approvals and morph preview/approve flow keep working: the no-op rule runs before the approval check so preview
  and approval see the same `source_sha256`. PASS.
- Spec folder through Spec Kit. PASS.

## Project Structure

```text
src/cli/main.cpp                       # noOpResult(), registerOverlaps(), wiring in cmdChartWrite
tests/cli/write_noop_overlap.cmake     # AC-1, AC-2
tests/cli/CMakeLists.txt
```

## Complexity Tracking

None.
