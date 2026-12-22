# Implementation Plan: Correct an imported song's notation without changing its timing (extends MG-017)

**Branch**: `feat/r7-g028-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free analysis unit beside the import preview (MG-2995) applies a notation correction (opening key, opening meter)
to an imported song. It rebuilds the time map with the corrected opening meter and re-anchors every later meter change,
key change and section to the bar that starts at its old tick; when a tick is not a bar start, or the key or meter is
invalid, it refuses with a code and one plain sentence and leaves the song unchanged. Notes, tempo changes and chord
events are never touched. Nothing runs unless the caller applies a correction, so stored songs and imports are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC) | **Primary Dependencies**: mg_core only (core time map, theory scale lookup)
**Storage**: none (in-memory song) | **Testing**: mg_core_tests program, CTest `backlog.r8_004.ac01`
**Target Platform**: Windows x64 (Linux/macOS build the same source) | **Project Type**: library unit
**Performance Goals**: linear in the number of bar-anchored items | **Constraints**: Qt-free, offline, no MIDI writer
**Scale/Scope**: one header, one source, one test program

## Constitution Check

- Qt-free core: the unit lives in src/analysis and includes only core and theory headers. PASS
- Stored songs unchanged: no default, reader or serializer changes. PASS
- No provider, network or spend. PASS
- Spec Kit folder complete before merge. PASS

## Project Structure

```text
include/midigenesis/analysis/notation_correction.h   # NotationCorrection, CorrectionOutcome, correctNotation
src/analysis/notation_correction.cpp
tests/core_standalone/mg2277_notation_correction.cpp # ac01 (builds its own SMF bytes, reads with readSmf/smfToComposition)
tests/analysis/CMakeLists.txt                        # registration (appended block)
```

**Structure Decision**: beside src/analysis/import_preview.cpp (MG-2995), so the studio's import preview can offer it
later; the MIDI reader and writer (slot 5) are not changed.
