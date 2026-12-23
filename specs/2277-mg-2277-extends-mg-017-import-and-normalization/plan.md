# Implementation Plan: Correct imported notation without changing timing (MG-2277)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2277-mg-2277-extends-mg-017-import-and-normalization/spec.md`

## Summary

A Qt-free correction step, `mg::analysis::correctNotation(song, correction)`, sets an imported song's opening key and/or
opening meter. It works on a copy and commits only when every later meter change, key change and section boundary still
starts a bar at its unchanged tick; otherwise it refuses with `notation.would_move` and the song is untouched. Invalid
keys (`notation.bad_key`) and meters (`notation.bad_meter`, the TimeMap's own range rule) are refused the same way.
Notes, tempos and chord events are never touched. The import preview (MG-2995, src/gui, slot 8) will call it; that wiring
is a reported split.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core: `Composition`, `TimeMap` (ticks <-> bars, `setMeter` validation), theory scale lookup
(`theory::findScale`), the MG-017 SMF importer (`midi::readSmf`) in the test.

**Storage**: none; the song in memory before it is opened.

**Testing**: CTest program `mg2277_notation_correction` in `mg_core_tests` (tests/analysis), test `backlog.r8_004.ac01`.

**Target Platform**: Windows x64 of record; Linux, macOS.

**Project Type**: desktop app; this change is a core library unit.

**Performance Goals**: linear in the number of meter changes, key changes and sections (the note list is copied once).

**Constraints**: Qt-free (mg_core); integer ticks; no provider call; stored songs unchanged (nothing runs by itself).

**Scale/Scope**: one header, one source file, one test program.

## Constitution Check

- II Offline deterministic core: Qt-free, deterministic, ticks unchanged. PASS
- III Modular: analysis module only; GUI wiring stays in the GUI module (split). PASS
- IV Verified MIDI correctness: the test reads independently built SMF bytes through the MG-017 importer and compares every
  note and event tick; refusals fail closed with the song unchanged. PASS
- V Proportionate verification: one focused test with a planted control. PASS

Re-check after design: PASS. Complexity Tracking: none.

## Project Structure

### Documentation (this feature)

```text
specs/2277-mg-2277-extends-mg-017-import-and-normalization/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/notation-correction.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/notation_correction.h
src/analysis/notation_correction.cpp        (added to mg_core sources)
tests/core_standalone/mg2277_notation_correction.cpp
tests/analysis/CMakeLists.txt               (registration of backlog.r8_004.ac01)
```

**Structure Decision**: existing layout; the unit sits beside `import_preview` in the analysis module.
