# Implementation Plan: chart-import names lanes by part, not channel order

**Branch**: `feat/mg-3728-import-fidelity` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The MG-3714 importer keys parts by (track, channel) instead of channel and chooses each part's lane in three steps:
the track name, then the GM program (drum parts: the GM drum map of their most frequent pitch), then the dialect's pool
order with a warning. Named parts choose first, then program parts, then order parts; same-pitch overlap lanes come
last. The writer, the chart format and the self-check (per channel) are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core only (src/mgl, src/midi); no Qt, no I/O in the importer
**Storage**: N/A (the CLI writes the chart and report as before)
**Testing**: CTest `core.chart_import` (tests/mgl/chart_import_check.cpp, planted SMF bytes built in the test) and
`cli.chart_import` (tests/cli/chart_import.cmake)
**Target Platform**: Windows x64 of record; Linux and macOS development builds
**Project Type**: library + CLI (`midigenesis chart-import`) + MCP tool (`chart.import_midi`, same core)
**Performance Goals**: the MG-3714 bound holds: 10,000 notes imported in under 5 s
**Constraints**: byte-identical reruns; charts without the new behaviour's inputs keep their meaning
**Scale/Scope**: one source file (src/mgl/chart_import.cpp), one CLI function, two tests

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS.
- II Local-first, deterministic core: the importer stays in mg_core with no I/O; ordering is fully specified (track,
  channel, fixed tables). PASS.
- IV Verified MIDI correctness: the per-channel round-trip self-check still refuses any mismatch; planted fixtures
  check lane placement and the exported track names. PASS.
- V Proportionate verification: the feature's own tests plus the touched CLI test. PASS.
- VI Honest claims: real-song validation is research's and Music's, reported as counts outside the committed tests.
  PASS.
- VII Provenance and privacy: planted fixtures only; no song, title or artist in the repository. PASS.

## Project Structure

```text
src/mgl/chart_import.cpp        part keying, lane choice, report parts and diagnostics
src/cli/main.cpp                cmdChartImport: print report warnings on stderr
tests/mgl/chart_import_check.cpp  planted AC-1..AC-4 cases
tests/cli/chart_import.cmake    warning on stderr, exit 0
```

## Design

1. Read: each note keeps its track (already stored). Track names: the first non-empty FF03 per track.
2. Parts: group notes by (track, channel), ordered by track then channel. The program is the one in effect on the
   channel at the channel's first note (as before, per channel). Unused program changes are still reported.
3. Overlap packing first (per part, as now) gives each part k >= 1 lane slots; slot 0 is the primary.
4. Primary lanes: pass 1 named parts (research.md R1), pass 2 drum-pitch or program parts (R2, R3), pass 3 order.
   A preferred lane that is taken skips to the next step. Then extra slots take free lanes from the pools.
5. LANE lines: one per used lane, channel of its part, the channel's program.
6. Report: parts gain `track`, `track_name`, `lane_from`; a new `diagnostics` list (code, count, track) holds
   `chart.import.lane_by_program` and `chart.import.lane_by_order`.
7. Self-check: unchanged (per channel).
8. CLI: after a successful import, each `diagnostics` entry whose code is `chart.import.lane_by_order` prints
   `warning: chart.import.lane_by_order: N part(s) took a lane by order (no lane name, no fitting program)` on stderr.

## Complexity Tracking

None.
