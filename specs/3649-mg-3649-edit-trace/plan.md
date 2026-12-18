# Implementation Plan: Directive-to-occurrence edit trace (mg.edit.trace/1)

**Branch**: `feat/mg-3649-factory-next` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free core unit builds `mg.edit.trace/1` for one lane and section from the before and after chart text.

1. It compiles both texts, with MG-3595 traces.
2. It takes the lane's section notes in extraction order, giving the scope index.
3. It reads the `events` MIDI ids from both SMF byte strings.
4. It pairs the notes: by the caller's index map (chart-morph), else by `midi::pairEvents` (chart-write, chart-replace).
5. It lists every added, removed, changed, reverted and trimmed occurrence under its directive.

morphChart, writeChart and replaceChart attach the trace. MCP widens the output schema by one optional field.
chart_review.py embeds the trace in each review block and adds `occurrence_id` to the events. coverage.py counts a
traced block from the trace. review_evidence.py and accept.py are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3 for the two experiment scripts (thin)
**Primary Dependencies**: mg_core (`mgl/chart`, `midi/note_events`), nothing new
**Storage**: none (result JSON only)
**Testing**: core_standalone check program (planted kinds, determinism), CLI CMake test (chart-morph and chart-write
`edit_trace`), coverage_test.py case
**Target Platform**: Windows x64 of record; Linux and macOS dev
**Project Type**: library and CLI
**Performance Goals**: the trace adds two compiles per write (before and after). At most 4096 notes per scope, so this
is well under the existing write cost.
**Constraints**: Qt-free, offline, deterministic bytes. No new id scheme: the occurrence id is the `events` id.
**Scale/Scope**: one lane and section per trace; a replace has one trace per scope

## Constitution Check

- I Native toolchains: C++/CMake only; Python only in scripts/experiments (thin, two small edits). PASS
- II Local-first, offline, deterministic core: no I/O beyond the request; byte-identical output tested. PASS
- III Modular engines: new mgl unit `edit_trace`, no Qt, no new dependency. PASS
- IV Verified MIDI correctness: ids read from the SMF bytes the write produced, never synthesised. PASS
- V Proportionate verification: planted fixture per kind plus targeted CLI and coverage tests. PASS
- VI Honest measurable quality: reverted and trimmed occurrences are listed, never counted as changes. PASS
- VII Provenance: dev fixture only. PASS

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3649-mg-3649-edit-trace/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/edit-trace.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/mgl/edit_trace.h      # TraceRequest, editTrace
src/mgl/edit_trace.cpp                     # the trace
src/mgl/chart_writer.cpp                   # morphChart / writeChartImpl / replaceChart attach edit_trace
src/mcp/tools/mgl_tools.cpp                # output schema: optional edit_trace object
tests/core_standalone/edit_trace_check.cpp # planted add, remove, repitch, move, revert, trim; determinism; ids resolve
tests/cli/chart_edit_trace.cmake           # chart-morph and chart-write CLI results carry the trace
scripts/experiments/review/chart_review.py # embed the trace, occurrence_id on events
scripts/experiments/review/coverage.py     # count from the trace when present
scripts/experiments/review/tests/coverage_test.py
docs/cli/README.md                         # schema section
```

**Structure Decision**: one new core unit next to chart_writer; the hooks are small additions at the three result
points.

## Complexity Tracking

None.
