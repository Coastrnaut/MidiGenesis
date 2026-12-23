# Implementation Plan: an early note at a section's first beat (MG-4037)

**Branch**: `fix/mg-4037-early-note` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The chart builder (src/mgl/chart_expand.cpp) finds each placed note's bar by its sounding time. A pattern note with a
negative `late` on a section's first step sounds before the section, so the lookup finds no bar and the builder raises
"starts outside its bars". The fix records, per placed note, how far its own `late` pushed it (`early`, ticks) and its
pattern name. Only a note that lies before its section's first tick and whose written time (sounding time + early) is
inside the section is given bar 1. Derived lanes and mutes find such a note by its written time. Every other outside
note is refused with lane, pattern, section, tick and bar range. In the song's first section the note writer's existing
clamp at tick 0 applies, and a new note-level remark `chart.note.early_start` says so.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt-free mg_core
**Primary Dependencies**: none new
**Storage**: N/A
**Testing**: CTest: `chart.early_note` (mg_core_tests program chart_early_note_check) and `chart.early_note_fixtures_identical` (cmake -P driver over every .mgchart fixture against a stored table)
**Target Platform**: Windows x64 of record; Linux and macOS build the same core
**Project Type**: library + CLI
**Performance Goals**: no measurable change (one subtraction per placed note)
**Constraints**: byte-identical output for every chart that builds today (FR-005)
**Scale/Scope**: 60 chart fixtures x 2 dialects x 2 program settings = 240 exports

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Local-first, deterministic core: no network, no randomness change (looseness draws are unchanged). PASS
- III Modular engines: only the chart builder and its code table change. PASS
- IV Verified MIDI correctness: the writer's same-pitch trim still removes overlap and zero-length notes; the test reads
  the SMF and checks every pitch. PASS
- V Proportionate verification: the feature tests plus the byte-identity run over every fixture. PASS
- VI Honest claims: the remark says the note was moved to the song's start. PASS
- VII Provenance and privacy: synthetic charts only; the two lost songs are only read to reproduce the error. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4037-mg-4037-chart-early-note-section-start/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/early-note.md
└── checklists/requirements.md, chart.md
```

### Source Code (repository root)

```text
src/mgl/chart_expand.cpp          Placed.early / Placed.pattern, bar lookup, derived and mute lookups, refusal text, remark
src/mgl/chart_codes.cpp           chart.note.early_start (note)
docs/mgl/chart.md                 the code and where an early note belongs
tests/core_standalone/chart_early_note_check.cpp
tests/cli/chart_early_note_bytes.cmake, tests/fixtures/chart/mg4037/before.tsv
tests/cli/CMakeLists.txt          the two tests
```

**Structure Decision**: single project; changes stay inside the chart builder.

## Complexity Tracking

None.
