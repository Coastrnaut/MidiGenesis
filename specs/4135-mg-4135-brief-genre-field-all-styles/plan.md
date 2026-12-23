# Implementation Plan: MG-4135 The genre field of a brief accepts every style the program lists

**Branch**: `fix/brief-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One function in the generators returns the ids of the program's genre profiles (the list the song flow already reports as available).
The brief's genre check, the command line's brief option, the studio's brief genre list and the song flow's "available" list read it.
An unknown genre is refused with that list.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core generators (genre profiles), composer (brief), cli (brief options, studio song),
gui (brief panel, Qt) | **Storage**: none (the stored value stays the id) | **Testing**: core check `brief_genre_check` (modes accepted,
unknown, one-list, planted), the CLI script `brief_genre.cmake` (a brief file with "rock" through `midigenesis_ws compose`, `--preset rock`
with a brief option through `midigenesis generate`), a case of tests/gui/test_brief_panel.cpp | **Target Platform**: Windows x64 of record,
Linux and macOS | **Constraints**: Qt-free core; stored briefs keep their bytes | **Scope**: about 40 lines

## Constitution Check

- Qt-free core: the list lives in mg_core generators; only the brief panel (gui) reads it from Qt. PASS.
- Offline default: nothing sent. PASS.
- Fixture preservation: every genre a stored brief could name is still accepted; no hash changes. PASS.
- Interfaces: the refusal message of `composer.brief.issue` for the genre field gains the list of ids. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/generators/genre_profiles.h, src/generators/genre_profiles.cpp   genreProfileIds (the one list)
src/composer/brief.cpp                       knownGenre and its issue text
src/cli/brief_options.cpp                    --preset as the brief's genre
src/cli/studio/studio_song.cpp               "available"
src/gui/brief_panel.cpp                      the genre list
tests/core_standalone/brief_genre_check.cpp, tests/cli/brief_genre.cmake, tests/gui/test_brief_panel.cpp
```

Not changed on purpose: the simple compose page, the composer session window, the planner's prompt and the song templates (spec
Assumptions).

## Complexity Tracking

None.
