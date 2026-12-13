# Implementation Plan: A low one-voice track is imported as the bass

**Branch**: `feat/b1000-midi-import` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A new small module opens a MIDI file the way a person opens it: read, build the song, then this rule. The four places where a person opens
a file call it. `readSmf` and `smfToComposition` stay as they are for every other caller.

## Technical Context

**Language/Version**: C++20, Qt-free core
**Primary Dependencies**: `midi::readSmf`, `midi::smfToComposition`
**Storage**: none
**Testing**: `backlog.cap_0593.ac01_infer_bass_role_from_register` (core)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: core library, command line and desktop application
**Performance Goals**: one pass over the notes of each candidate track
**Constraints**: FR-004; no golden file of the plain reader changes
**Scale/Scope**: one new header and source, four call sites, one test program

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: yes. Offline: no connection. One song service: the import stores through the existing paths. Frozen outputs: unchanged,
  because the plain reader is unchanged.

No violation to justify.

## Project Structure

```text
include/midigenesis/midi/song_open.h   openSong, openSongFile, assignBassByRegister
src/midi/song_open.cpp
src/cli/main.cpp                       loadAny
src/gui/mainwindow.cpp                 importMidiFile
src/workspace/legacy_import.cpp        readLegacy, MIDI case
src/workspace/midi_reimport.cpp        the song's own export is read by the same rule
tests/core_standalone/song_open_check.cpp
```

**Structure Decision**: a separate module, because the same entry point also carries the title (MG-1657), the limits (MG-1601) and the lenient
mode (MG-1604).

## Complexity Tracking

None.
