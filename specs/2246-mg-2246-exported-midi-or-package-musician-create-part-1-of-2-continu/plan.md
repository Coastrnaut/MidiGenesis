# Implementation Plan: Chord symbols, no sound changes, and production MIDI from the studio command

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Three options on existing paths: the score writer gets chord symbols, the production exporter can leave out program changes, and `studio export` gets the format
`production`, which calls the same exporter as `midi-export`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `core.musicxml_chord_symbols`, `cli.export_chord_symbols`, `cli.midi_export.no_program_changes`, `cli.studio_export_production` (new); `gui` guided export test (extended); written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: none; one more pass over the events of one song

**Constraints**: default exports byte-identical; Qt-free core; no network

**Scale/Scope**: existing exporter files, no new module

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): no network, no clock in any output. Pass.
- III, IV (modules, MIDI correctness): the written files are read back by the independent reader. Pass.
- V (test first): each test has a planted or refused case; running them is left to the final test run. Pass.
- VI (honest results): nothing is claimed about a DAW, a notation program or a device. Pass.
- VII (privacy, provenance): no new data is stored or sent. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/export/package.h            # ScoreOptions, BundleOptions::chordSymbols
src/export/package.cpp                         # harmony elements
include/midigenesis/export/production_midi.h   # ProductionOptions::programChanges
src/export/production_midi.cpp
src/export/export_assistant.cpp, include/midigenesis/export/export_assistant.h   # AssistantChoice::programChanges
src/gui/export_assistant_dialog.*              # the check box
src/cli/main.cpp                               # --chord-symbols, --no-program-changes
src/cli/studio/studio_album_export.cpp         # format production, chord_symbols, no_program_changes, exclude_muted, articulations
tests/..., docs/cli/README.md, docs/guides/professional.md, docs/lab/reference/production/midi-production-export.md
```

**Structure Decision**: extend the existing exporter; no new module.

## Complexity Tracking

No violation.
