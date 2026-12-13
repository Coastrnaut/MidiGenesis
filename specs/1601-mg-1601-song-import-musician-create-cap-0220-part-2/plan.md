# Implementation Plan: A refused large MIDI file names its size and the limit

**Branch**: `feat/b1000-midi-import` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`readSmf` writes both numbers into the messages of its six limits. `readMidiFile` in the song_open module does the same for a file that is too large
to be read. `isOverLimit(code)` lets the Studio choose its words.

## Technical Context

**Language/Version**: C++20, Qt-free core
**Primary Dependencies**: `midi::readSmf`, `midi::readFileBytes`
**Storage**: none
**Testing**: `backlog.cap_0220.ac02_large_file_limit_named` (core)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: core library, command line and desktop application
**Performance Goals**: FR-005
**Constraints**: messages still end with " at offset N" (MG-1038); `readFileBytes` keeps its text, which other callers and a test rely on
**Scale/Scope**: smf.cpp, song_open and its callers

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: yes. Security limits: unchanged. Offline: no connection.

No violation to justify.

## Project Structure

```text
src/midi/smf.cpp                       messages of the limits
include/midigenesis/midi/song_open.h   readMidiFile, isOverLimit
src/midi/song_open.cpp
src/cli/main.cpp, src/workspace/legacy_import.cpp, src/gui/mainwindow.cpp
tests/core_standalone/song_open_check.cpp
```

**Structure Decision**: the messages are made where the limits are checked.

## Complexity Tracking

None.
