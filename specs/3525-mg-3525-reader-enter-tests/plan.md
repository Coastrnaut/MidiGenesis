# Implementation Plan: MIDI reader refusals and the Enter key have tests

**Branch**: `feat/b1000-midi-import` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One new case in the core test program for the three refusals. One new offscreen test program for the four lists with one shared check and a planted
list. On macOS the four lists get `enterActivates(view)`.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the lists
**Primary Dependencies**: `midi::openSong`, `ws::readLegacy`, `QAbstractItemView`
**Storage**: none
**Testing**: `backlog.mg_3525.ac01_reader_refuses_each_limit` (core), `backlog.mg_3525.ac02_enter_in_lists` (Studio, offscreen)
**Target Platform**: Windows x64 of record; Linux; macOS for the added lines
**Project Type**: core library and desktop application
**Performance Goals**: none
**Constraints**: the added lines stand inside `#ifdef Q_OS_MACOS`
**Scale/Scope**: four source files, two tests

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the reader test needs no Qt. Accessibility by keyboard: this is the point of story 2. Offline: no connection.

No violation to justify.

## Project Structure

```text
src/gui/instrument_browser.cpp, panels_tab.cpp, start_screen.cpp, settings_window.cpp
tests/core_standalone/song_open_check.cpp     case "refusals"
tests/gui/test_enter_key.cpp                  new
tests/workspace_import.cmake, tests/qt/CMakeLists.txt
```

**Structure Decision**: one test program for all four lists, so that the same check is used for them and for the planted list.

## Complexity Tracking

None.
