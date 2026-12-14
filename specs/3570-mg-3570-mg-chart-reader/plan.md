# Implementation Plan: MG Chart reader (.mgchart)

**Branch**: `feat/mg-3570-3574-chart-parity` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free reader of MG Chart text in `src/mgl/chart_reader.cpp` with its header `include/midigenesis/mgl/chart.h`.
It is a line-by-line port of the reading half (`Builder.read` and everything it calls) of the two pipeline builders,
with one dialect switch for the differences (lanes, drum names, loudness letters, `SWING`, `swing=`/`late=`,
`PART`, the three funk lenient readings). It returns a `ChartDocument`: header values, patterns with their written
events and controls, sections with their occurrences, layers, and diagnostics worded like the builder's problem lines.
Expansion to notes (MG-3571) reads this document; the reader itself makes no notes.

## Technical Context

**Language/Version**: C++20 (MSVC of record), part of `mg_core` (unit `mg_core_mgl`, picked up by the existing glob)
**Primary Dependencies**: none beyond the core (`midigenesis/core/result.h`); no Qt, no network, no files
**Storage**: none (text in, document out)
**Testing**: `tests/mgl/chart_reader_check.cpp` (mg_test_program in `mg_core_tests`), CTest `core.chart_reader`; written and compiled, not run (BUILD-1000)
**Target Platform**: Windows x64 of record; Linux and macOS compile the same file
**Project Type**: library code in the core plus a test program
**Performance Goals**: a 1,500-line chart reads in well under a second; the 400-song run is dominated by file reads
**Constraints**: Python-equal reading: UTF-8 with replacement characters, `str.splitlines`, Unicode whitespace for
`split`/`strip`, CPython float parsing (correctly rounded) and float floor division/modulo, `int()` literal rules,
the builders' regular expressions ported by hand (no `std::regex`, so no locale or backtracking surprises)
**Scale/Scope**: about 700 lines of C++; 26 + 27 lanes, 32 + 45 drum names

## Constitution Check

- I Native toolchains: plain C++20 in the existing core; no new tool. Pass.
- II Local-first, offline, deterministic: pure function of the text and dialect; no clock, no randomness at reading. Pass.
- III Modular engines: beside MGL, MGL untouched. Pass.
- IV Verified MIDI correctness: the reader writes no MIDI; MG-3572 proves the bytes. Pass.
- V Test-first, evidence-backed: tests written and compiled before the parity run; run deferred by the BUILD-1000 owner rule (recorded, not hidden). Pass with the recorded deferral.
- VI Honest claims: diagnostics equality is measured over the corpus in MG-3574, not asserted. Pass.
- VII Provenance and licence: the fixtures are our own pipeline outputs (owner's songs); MIT unchanged. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3570-mg-3570-mg-chart-reader/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/chart-reader.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart.h        ChartDocument, readChart(), dialect tables (shared with MG-3571)
src/mgl/chart_reader.cpp               the reading port
src/mgl/chart_text.cpp                 Python-equal text and number helpers (splitlines, split, strip, int(), float)
tests/mgl/chart_reader_check.cpp       reader tests (core.chart_reader)
tests/fixtures/chart/                  industrial-035.mgchart, funk-002.mgchart (+ expected hashes, MG-3572)
```

**Structure Decision**: inside `src/mgl` (owner brief allows src/mgl or a new core folder; src/mgl needs no CMake
change because `mg_core_mgl` globs `src/mgl/*.cpp`). Test registration goes in the mgl area list `tests/mgl/CMakeLists.txt`.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| Hand-ported regular expressions instead of `std::regex` | exact Python semantics, no locale, predictable cost | `std::regex` ECMAScript differs from Python `re` in `\s`, `\d` and fullmatch; slower on 400 songs |
