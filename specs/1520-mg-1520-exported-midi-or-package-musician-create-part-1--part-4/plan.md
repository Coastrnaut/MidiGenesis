# Implementation Plan: midi-export creates its folder

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The production export gets an option that says it may make its folder. Only the command line sets it. The folders are made after all checks, directly
before the first write, and the ones it made are removed again when the export fails.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `cli.midi_export.creates_folders` (new), `test_production_midi`; written and compiled, not run in this build phase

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
include/midigenesis/export/production_midi.h   # ProductionOptions::createFolders
src/export/production_midi.cpp                 # make and, on failure, remove the folders
src/cli/main.cpp                               # cmdMidiExport sets the option
tests/cmake/midi_export_creates_folders.cmake  # cli.midi_export.creates_folders
docs/cli/README.md, docs/lab/reference/guides/song-and-album.md
```

**Structure Decision**: extend the existing exporter; no new module.

## Complexity Tracking

No violation.
