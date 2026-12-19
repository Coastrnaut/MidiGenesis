# Implementation Plan: Exported MIDI carries the chart's SOUND programs

**Branch**: `feat/mg-3742-3764-export` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The chart reader keeps each SOUND line's program (lane code or KIT, value, line) instead of dropping it. A new expand
option, off by default, turns those programs into the lane's tick-0 Program Change (the MG-3714 LANE-program slot) with
the precedence LANE > own SOUND > KIT for drum lanes, and drops the CHART 3 "SOUND writes nothing" warning of each line
it applied. The CLI chart export and the MCP `chart.export_midi` tool switch the option on (the CLI not under
unless `--sound-programs` is absent or `--reader-check` is given; lead decision: opt-in, see spec Clarifications); every other compile keeps the option off and its bytes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core chart reader/expander/writer (include/midigenesis/mgl/chart.h)
**Storage**: files only
**Testing**: CTest script `cli.chart_sound_programs`; existing `mcp.chart_cli_parity` (CLI vs MCP bytes)
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: CLI and MCP tool over a Qt-free library
**Performance Goals**: none (a map lookup per lane)
**Constraints**: charts without SOUND programs byte-identical; option off by default so factory delivery, reproof,
rebuild, analysis and identity keep their bytes; mg_core Qt-free
**Scale/Scope**: 26-27 lanes per dialect

## Constitution Check

- II Deterministic core: same chart and flags, same bytes; no I/O in mg_core. PASS
- III Safe optional integrations: the MCP tool's schema is unchanged; output stays the CLI's bytes. PASS
- IV Verified MIDI correctness: the test reads the written tracks and checks the Program Change events and the
  pinned hash of a chart without SOUND lines. PASS
- VII Provenance: planted fixtures only. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/mgl/chart.h      # ChartDocument::soundPrograms, ExpandOptions::soundPrograms, BuiltLane::programFromSound
src/mgl/chart_reader.cpp             # doSound keeps the program and line
src/mgl/chart_expand.cpp             # Builder applies the precedence; drops the applied lines' CHART 3 warning
src/cli/main.cpp                     # midi-export chart path: option, --sound-programs, summary, shared-channel warning
src/mcp/tools/mgl_tools.cpp          # chart.export_midi: option on
tests/cli/chart_sound_programs.cmake # AC-1..AC-3
tests/cli/CMakeLists.txt             # registration
```

**Structure Decision**: extend the chart module; no new target.

Also src/cli/suggest.cpp (FR-008): a reference MIDI with SOUND programs is verified against the programs compile and scored as the program-free export.

## Complexity Tracking

None.
