# Implementation Plan: Dead-section findings that ignore a lead gap under playing accompaniment

**Branch**: `feat/w1-g023-studio-song-cli` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function marks, bar by bar, whether any unmuted note with velocity above 0 sounds in the bar (start before the
bar end and end after the bar start), then turns each run of silent bars up to the last sounding bar into one advisory
`song.dead_section` finding with a song-wide location from the shared findings code. A read-only studio command
`studio song dead-sections` prints them in the shared findings form.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (score, time map, findings: `Finding`, `locateNotes`, `findingsJson`)
**Storage**: none (read-only)
**Testing**: `song_measure_check dead` in mg_core_tests, registered as `backlog.cap_0234.ac02_lead_gap_not_dead_section`;
the studio catalogue example tests run the command examples.
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Project Type**: library function plus CLI command
**Performance Goals**: one pass over the notes per bar range; a 200-bar song with 5,000 notes in well under a second.
**Constraints**: Qt-free core; offline; deterministic bytes.
**Scale/Scope**: one function, one command, one check.

## Constitution Check

- Qt-free core: the function is in src/analysis. Pass.
- Offline, read-only: no provider, network or write. Pass.
- No quality claim: advisory finding with a message that describes the notes. Pass.

## Project Structure

```text
include/midigenesis/analysis/dead_sections.h   # new
src/analysis/dead_sections.cpp                 # new
src/cli/studio/studio_song_measure.cpp         # adds `song dead-sections`
tests/analysis/song_measure_check.cpp          # adds the `dead` case
tests/analysis/CMakeLists.txt                  # registers the test
```

## Complexity Tracking

None.
