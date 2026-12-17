# Implementation Plan: Chart write explicit empty TAKE (MG-3673)

**Branch**: `feat/mg-3673-factory-next` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Add an explicit empty preserve take to the chart grammar (`TAKE LANE preserve [order N ...] empty`, CHART 3 or later only) and an `empty: true` request field to chart-write. The empty write reuses the existing single-line edit, readback, locked-note, protection and protected-MIDI checks unchanged, and adds an `emptied` removal report. The CLI gains `--empty`, and the MCP `chart.write` schema accepts `empty` and an empty `notes` list.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new; mg_core (Qt-free) for the reader, expander and writer; mg_mcp for the tool schema; the CLI in src/cli/main.cpp
**Storage**: chart text in and out; no files are written by the core
**Testing**: a new core check `tests/mgl/chart_empty_take_check.cpp` (`core.chart_empty_take`), the existing `mcp.chart_write`, `core.chart_protection` and chart format checks, and a CLI script `tests/cli/chart_empty_take.cmake`
**Target Platform**: Windows x64 primary; Linux and macOS through CI
**Project Type**: library + CLI + MCP tool
**Performance Goals**: no change (one extra comparison per TAKE line)
**Constraints**: charts without the new form are byte-identical in reading, building and writing; the core stays Qt-free
**Scale/Scope**: about 80 lines of product code across 4 files

## Constitution Check

- Principle I (platforms): no platform code. PASS
- Qt-free core: reader, expander and writer changes are in src/mgl (mg_core). PASS
- Historical fixtures and hashes: unchanged; the new form needs CHART 3 and the empty field, which no existing chart or request uses. PASS
- Offline default, no network: not touched. PASS
- Locks and transactional edits: the empty write keeps the locked notes and runs the protection record checks of MG-3619. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3673-mg-3673-chart-empty-take/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/empty-take.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart.h      # LaneTake::empty flag
src/mgl/chart_reader.cpp             # parse `empty`, CHART 3 gate
src/mgl/chart_writer.cpp             # empty:true request, line, emptied report
src/cli/main.cpp                     # --empty for chart-write
src/mcp/tools/mgl_tools.cpp          # chart.write schema: empty, notes minItems 0, emptied output
tests/mgl/chart_empty_take_check.cpp # new core check
tests/mgl/CMakeLists.txt             # register core.chart_empty_take
tests/cli/chart_empty_take.cmake     # CLI parity
docs/cli/README.md                   # one paragraph on --empty
```

**Structure Decision**: extend the existing chart reader and writer in place; no new library.

## Complexity Tracking

None.
