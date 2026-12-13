# Implementation Plan: Cantus harmonisation shows the candidates it rejected

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The MG-029 search body in `src/theory/voice_counterpoint_instruments.cpp` moves into one internal function taking an
optional trace pointer. `generateFirstSpecies` passes none (same code path, same draws, byte-identical output).
New `generateFirstSpeciesTraced` passes a trace and returns `CounterpointTrace` (chosen line, rejections, total); new
`counterpointTraceLines` formats it. Declared in `include/midigenesis/theory/theory.h` (MG-029 section). One core test,
written and compiled, not run.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: `mg_core` (theory) | **Testing**: `cantus_trace_check` (CTest
`backlog.cap_0180.ac07_cantus_backtracking_shows_rejects`, `tests/generators/CMakeLists.txt`); written and compiled, not
run

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Deterministic core | Pass: trace recording draws nothing |
| III. Modular engines | Pass |
| IV. MIDI correctness | Pass: no output change |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI. Honest claims | Pass: a cut list states its total |
| VII. Provenance | Pass (MG-029) |

## Project Structure

```text
include/midigenesis/theory/theory.h                   CounterpointReject, CounterpointTrace, traced generator, lines
src/theory/voice_counterpoint_instruments.cpp         shared search with optional trace
tests/core_standalone/cantus_trace_check.cpp
tests/generators/CMakeLists.txt
```

## Requests

- CLI/MCP (`melody_tools`) and GUI: show the trace beside the result. Lead: audit rows.
