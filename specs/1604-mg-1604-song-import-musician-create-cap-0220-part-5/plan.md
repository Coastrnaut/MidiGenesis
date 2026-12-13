# Implementation Plan: Open a slightly damaged MIDI file and count what was lost

**Branch**: `feat/b1000-midi-import` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The loop that reads the events of one track becomes a function that both readers use. `readSmf` keeps its behaviour. `readSmfLenient` walks over the chunks
itself, finds the next track after a damage, and collects losses. `openSong` takes the mode as an option and adds the closed notes.

## Technical Context

**Language/Version**: C++20, Qt-free core; Qt 6 Widgets for the question
**Primary Dependencies**: `midi::readSmf`, song_open (MG-2234)
**Storage**: none; losses go into the import report of the new song folder as dropped items
**Testing**: `backlog.cap_0220.ac05_lenient_import_counts_losses` (core); `backlog.mg_1604.studio_asks_before_opening_damaged_file` (Studio)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: core library, command line and desktop application
**Performance Goals**: each byte is looked at a fixed number of times
**Constraints**: FR-001, FR-005; the messages and places of the strict reader are compared by the independent oracle tests
**Scale/Scope**: smf, song_open, two commands, one question

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: yes. Security limits: the same checks run in both readers. No silent fallback: the person chooses and reads the losses. Offline: yes.

No violation to justify.

## Project Structure

```text
include/midigenesis/midi/smf.h, src/midi/smf.cpp        readSmfLenient, SmfLoss
include/midigenesis/midi/song_open.h, src/midi/song_open.cpp   OpenOptions, losses
include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp
src/cli/main.cpp, src/cli_ws/ws_cli.cpp                 --lenient
src/gui/mainwindow.cpp                                  importDamagedBox
tests/core_standalone/song_open_check.cpp, tests/gui/test_import_damaged.cpp
```

**Structure Decision**: one function reads events, so that a limit cannot differ between the modes.

## Complexity Tracking

None.
