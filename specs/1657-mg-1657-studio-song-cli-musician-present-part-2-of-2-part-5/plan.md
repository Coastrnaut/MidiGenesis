# Implementation Plan: An opened MIDI file is titled from its track name or its file name

**Branch**: `feat/b1000-midi-import` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`openSong` (MG-2234) gets the path of the file and sets the title after the song is built. The Studio stops setting its own title.

## Technical Context

**Language/Version**: C++20, Qt-free core
**Primary Dependencies**: `core/text.h`, `core/fs.h`
**Storage**: no format change
**Testing**: `backlog.cap_0236.ac05_import_title_from_track_or_stem` (core); the Studio's task path test `test_develop_idea_task_path`
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: core library, command line and desktop application
**Performance Goals**: none; a few short texts
**Constraints**: file names with non-ASCII letters work on Windows (UTF-8 paths)
**Scale/Scope**: song_open and its callers

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: yes. Offline: no connection. Stored songs are untouched. Re-import keeps the song's own title, by the existing service path.

No violation to justify.

## Project Structure

```text
include/midigenesis/midi/song_open.h   openSong(bytes, path), titleFromFile
src/midi/song_open.cpp
src/gui/mainwindow.cpp, mainwindow.h   the own title is removed
src/workspace/legacy_import.cpp        passes the path
tests/core_standalone/song_open_check.cpp
tests/gui/test_develop_idea_task_path.cpp
```

**Structure Decision**: one function for all places.

## Complexity Tracking

None.
