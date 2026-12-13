# Implementation Plan: turning a MIDI file into a song never hangs

**Branch**: `feat/b1000-import-2` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

The time map keeps the start of each metre change, so a position is found by halving the list instead of walking it. Many changes are set with
one sort. The conversion of a MIDI file collects the tempo changes and sets them at once, and three loops that searched a list per event
keep what they need.

## Technical Context

**Language/Version**: C++20, standard library only
**Primary Dependencies**: none
**Storage**: the saved form of a song is unchanged; the starts of the metre changes are not saved
**Testing**: `backlog.mg_3550.ac01_near_event_limit`, `backlog.mg_3550.ac02_same_as_one_by_one` (core)
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: core library
**Performance Goals**: FR-001, SC-001
**Constraints**: same notes, warnings and hashes for ordinary files
**Scale/Scope**: two source files, one test program

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: no new dependency. Deterministic output: FR-002. Tests: two, written and compiled, run deferred.

No violation to justify.

## Project Structure

```text
include/midigenesis/core/time.h, src/core/time.cpp     setTempos, setMeters, kLastBar, starts of the metre changes
src/midi/smf.cpp                                       smfToComposition
tests/core_standalone/import_scale_check.cpp           new
tests/workspace_import.cmake, tests/core_standalone/order_sites.tsv
```

**Structure Decision**: the search is made faster in the time map itself, so that every reader of positions gains.

## Complexity Tracking

None.
