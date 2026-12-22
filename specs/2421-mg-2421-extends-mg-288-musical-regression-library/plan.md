# Implementation Plan: MG-2421 Declared exceptions survive a song.mid round trip

**Branch**: `feat/r7-g007-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Song marks (MG-1527 chords, MG-1532 roles) gain a third kind, `mg:declare <name> <value>`, for the three analysis declarations
the metrics read (tensions, swing, style). Export with song marks writes them in the first track at tick 0; import reads them
back into the song's metadata. A new Qt-free check round-trips the MG-288 declared-exception cases and compares declarations
and exception verdicts.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core only (Qt-free)
**Storage**: none | **Testing**: CTest `backlog.r8_148.ac01` on mg_core_tests | **Target Platform**: Windows x64 (Linux/macOS CI)
**Project Type**: library + CLI | **Performance Goals**: n/a (a handful of events) | **Constraints**: byte-identical output without
song marks or without declarations; no golden changes | **Scale/Scope**: 2 source files, 1 header, 1 test

## Constitution Check

- I Platforms / Qt-free core: change is in src/midi (mg_core); no Qt. PASS
- Offline default: no network. PASS
- Determinism and historical hashes: marks are opt-in; songs without declarations produce identical bytes. PASS
- No copied music: test uses the library's original hand-built cases. PASS

## Project Structure

```text
include/midigenesis/midi/song_marks.h   readDeclarationMarks(), mark list in the header comment
src/midi/song_marks.cpp                 kDeclare, write in addSongMarks, isSongMark, readDeclarationMarks
src/midi/smf.cpp                        call readDeclarationMarks next to readChordMarks
tests/core_standalone/mg2421_declared_exception_roundtrip_check.cpp   new check
tests/privacy_provider_r7.cmake         registers backlog.r8_148.ac01
tests/governance/gate_core_step/core-step-dropped-tests.tsv   sorted row
```

Shared files: song_marks.* and smf.cpp (MIDI import/export; slot 5 export owns export/, not src/midi/song_marks; named in the report).

## Complexity Tracking

None.
