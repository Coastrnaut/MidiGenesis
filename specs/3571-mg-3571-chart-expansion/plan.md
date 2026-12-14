# Implementation Plan: MG Chart expansion to one editable score

**Branch**: `feat/mg-3570-3574-chart-parity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

`src/mgl/chart_expand.cpp` ports the building half of the two pipeline builders (`Builder.build`, `write_bends`,
`control`, `ornament`, `gesture`, `inside`, `diatonic`, funk `swung`) and the kit's `Part.note`, `Part.cc`,
`Part.bend`, `Song.section`, `Song.tempo` onto the `ChartDocument` of MG-3570. `src/mgl/chart_smf.cpp` ports
`kit.Song.save` (the byte writer) and converts the built song to `mg::Composition` (one track per lane) so
`validateComposition` and the Studio serve chart songs as they serve MGL songs. Timing looseness and loudness spread
draw from the existing exact CPython generator port (`analysis/py_random.h`). The rules carry the name
`mgchart-timing/1` (`kTimingRules`).

## Technical Context

**Language/Version**: C++20, `mg_core` unit `mg_core_mgl` (glob, no CMake change)
**Primary Dependencies**: core score/time types, `mg::analysis::pyrandom::PyRandom` (already in mg_core); no Qt
**Storage**: none (document in, bytes and score out)
**Testing**: `tests/mgl/chart_expand_check.cpp` (CTest `core.chart_expand`), written and compiled, not run (BUILD-1000)
**Target Platform**: Windows x64 of record; Linux/macOS compile the same code
**Project Type**: core library code plus a test program
**Performance Goals**: one song in well under a second (400 songs in minutes)
**Constraints**: Python float arithmetic order kept (ticks are doubles until the builder's `int()`), Python `int()`
truncation, `round()` not used by the builders, stable sort by (tick, priority) in the writer, dict insertion orders
(pitch groups in first-appearance order of the sorted notes, gesture lanes in first-gesture order)
**Scale/Scope**: about 600 lines of C++

## Constitution Check

- I Native toolchains: plain C++20 in the core. Pass.
- II Local-first, deterministic: the only randomness is the seeded generator, same seed same bytes. Pass.
- III Modular engines: beside MGL; feeds the same score type and validator. Pass.
- IV Verified MIDI correctness: byte equality with the delivered files is the test (fixtures, then 400 songs in MG-3574). Pass.
- V Test-first: tests written and compiled; run deferred by the BUILD-1000 owner rule (recorded). Pass with the recorded deferral.
- VI Honest claims: parity is measured, not asserted. Pass.
- VII Provenance: fixtures are our own pipeline outputs; MIT unchanged. Pass.

## Project Structure

```text
include/midigenesis/mgl/chart.h      BuiltSong, expandChart(), writeSmf(), toComposition(), compileChart() (declared in MG-3570's header)
src/mgl/chart_expand.cpp             the build port
src/mgl/chart_smf.cpp                writer port and score conversion, compileChart()
tests/mgl/chart_expand_check.cpp     core.chart_expand
tests/fixtures/chart/expected.tsv    fixture, dialect, delivered MIDI SHA-256
tests/core_standalone/order_sites.tsv  rows for new std::sort uses (MG-2769 rule)
```

**Structure Decision**: two files beside the reader; the writer is separate so MG-3572's decoder can stay independent
of it (the decoder never calls the writer).

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| A second SMF writer next to the existing exporter | byte equality with the builder (no running status, its event priorities, end-of-track at end+1920) | the existing exporter writes its own layout (programs, key signature), so bytes would differ |
