# Implementation Plan: chart-replace errors name the cause; working request example (MG-3751)

**Branch**: `feat/mg-3748-3752-cli-chart-ux` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The core `replaceChart` messages start with the request position (`source_sha256`, `lanes[I].notes[J]`, ...) and say
what to send instead; the command line turns a leading position into `REQUEST line N:` by locating it in the request
text, rewrites the `source` refusal, and adds request-example lines to the chart-replace usage.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core Json, sha256Hex (existing)
**Storage**: N/A | **Testing**: `tests/cli/replace_errors.cmake` (`cli.replace_errors`), existing `cli.chart_replace`
**Target Platform**: Windows x64; Linux/macOS dev | **Project Type**: CLI + Qt-free core
**Constraints**: mg_core stays Qt-free; error codes unchanged (`chart.replace.stale`, `.crossing`, `.note`, `.request`)
**Scale/Scope**: one core function, one CLI function, one usage entry

## Constitution Check

- Qt-free core: only `src/mgl/chart_writer.cpp` strings and an index lookup. PASS.
- Codes and exit codes unchanged (MG-3749). PASS.
- Spec folder through Spec Kit. PASS.

## Project Structure

```text
src/mgl/chart_writer.cpp     # replaceChart messages with positions; crossing-note hints
src/cli/main.cpp             # cmdChartReplace: line prefix, `source` message; usage example lines
tests/cli/replace_errors.cmake, tests/cli/CMakeLists.txt
```

## Complexity Tracking

None.
