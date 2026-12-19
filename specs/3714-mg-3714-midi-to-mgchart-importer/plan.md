# Implementation Plan: Whole-song MIDI to MGChart importer

**Branch**: `feat/mg-3714-midi-to-mgchart-importer` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function `mg::chart::importMidi(bytes, options)` in mg_core reads an SMF with the repository reader, groups
notes into parts by channel, maps them onto dialect lanes declared by a new CHART 3 `LANE` line, cuts the song into
sections at bar lines no note crosses, writes TAKE lines, tempo and metre lines, then compiles its own chart and checks
the round trip before returning. The CLI `chart-import` and the MCP tool `chart.import_midi` are thin wrappers.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core only (midi/smf reader, mgl chart reader, expander and SMF writer)
**Storage**: none in core; the CLI writes the chart and the optional report atomically
**Testing**: CTest: `core.chart_import` (in-process fixtures, mg_core_tests), `cli.chart_import` (CMake script driving
the CLI and `midi-export`), MCP catalogue and parity goldens
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: library + CLI + MCP tool
**Performance Goals**: 10,000-note song imported and self-checked in under 5 s (SC-006)
**Constraints**: Qt-free core, no I/O in core, deterministic bytes, charts without LANE lines unchanged byte for byte
**Scale/Scope**: songs up to 16 MiB of chart text; 27 (funk) or 26 (industrial) lanes

## Constitution Check

- I Native toolchains: C++ and CMake only; no new scripting. PASS
- II Local-first, deterministic core: importer in mg_core, no file/network/provider access, deterministic output. PASS
- III Modular engines: new module file beside the chart reader; MCP tool read-only, inline bytes, no paths. PASS
- IV Verified MIDI correctness: self-check round trip plus planted fixture tests; existing golden hashes unchanged.
  PASS
- V Proportionate verification: targeted tests plus the gate's product guards. PASS
- VI Honest claims: reports every left-out kind of content; no quality claim. PASS
- VII Provenance and privacy: fixtures planted in code; no dataset file read or committed. PASS

## Project Structure

```text
include/midigenesis/mgl/chart_import.h     # ImportOptions, ImportResult, importMidi
src/mgl/chart_import.cpp                   # the importer and its self-check
include/midigenesis/mgl/chart.h            # LaneMidi on ChartDocument, program on BuiltLane
src/mgl/chart_reader.cpp                   # CHART 3 LANE line
src/mgl/chart_expand.cpp                   # apply LANE channel and program to built lanes
src/mgl/chart_smf.cpp                      # program change at tick 0; composition program/channel
src/cli/main.cpp                           # chart-import command; midi-export chart limit 16 MiB
src/mcp/tools/mgl_tools.cpp, src/mcp/cli_parity.cpp   # chart.import_midi and its parity row
tests/mgl/chart_import_check.cpp, tests/mgl/CMakeLists.txt
tests/cli/chart_import.cmake, tests/cli/CMakeLists.txt
docs/mgl/chart.md (header.lane), docs/cli/README.md, docs/mcp/README.md; regenerated MCP and interface goldens
```

**Structure Decision**: one new core module plus small edits at the reader, expander and writer seams.

## Complexity Tracking

None. The LANE line is the smallest format change that lets programs and channels survive (research.md R1).
