# Implementation Plan: Estimate sections and chords of an imported MIDI file

**Branch**: `feat/b1000-midi-import` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A new core function fills empty sections and chords of a song. It reuses the form segmentation of MG-920 and joins its small parts. Opening a file calls
it when the person asked. Chords gain a mark that is saved only when it is set.

## Technical Context

**Language/Version**: C++20, Qt-free core; Qt 6 Widgets for the check box
**Primary Dependencies**: `analysis::formSegment` (MG-920), `theory::makeChord`, `midi::openSong` (MG-2234)
**Storage**: key "estimated" of a chord, written only when true, so old songs keep their bytes
**Testing**: `backlog.cap_0220.ac03_import_sections_and_chord_map` (core); `backlog.mg_1602.studio_estimates_on_request` (Studio)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: core library, command line and desktop application
**Performance Goals**: linear in notes for the chords; at most 1024 x 1024 bar comparisons for the sections
**Constraints**: FR-001, FR-004, SC-003; `formSegment` itself is compared with a reference and stays as it is
**Scale/Scope**: one new file pair, the chord mark in six readers, one check box, one option

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: yes. Deterministic: no random numbers, ties go to the first candidate. No fabricated evidence: the mark says that it is a guess, and no
  accuracy is claimed. Locks: a locked chord cannot be set, as before.

No violation to justify.

## Project Structure

```text
include/midigenesis/analysis/import_estimate.h, src/analysis/import_estimate.cpp   estimateImportedForm
include/midigenesis/core/score.h, src/core/score.cpp                               ChordEvent::estimated
src/generators/edit.cpp, src/arrange/harmony_lane.cpp                              the mark goes when the symbol is set; description
src/workspace/version_diff.cpp, src/orchestration/song_tools.cpp, src/ai/consent/context_scope.cpp, src/gui/editors.cpp   readers
src/midi/song_open.cpp, src/workspace/legacy_import.cpp, src/cli_ws/ws_cli.cpp, src/gui/develop_idea_panel.cpp, src/gui/mainwindow.cpp
tests/core_standalone/song_open_check.cpp, tests/gui/test_import_estimate.cpp
```

**Structure Decision**: the estimate is separate from the reader, so that the plain reader and all scoring stay unchanged.

## Complexity Tracking

None.
