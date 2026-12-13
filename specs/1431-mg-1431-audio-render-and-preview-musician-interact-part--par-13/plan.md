# Implementation Plan: See the articulation events before the export

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The exporter already decides every keyswitch and articulation controller in one place. That place now also records them. `--preview` prints the record and the
counts taken from the finished song in memory, and stops before writing.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `cli.midi_export.articulation_preview_matches` (new), compares with the independent reader `mg_oracle_smf --dump`; written and compiled, not run in this build phase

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
include/midigenesis/export/production_midi.h   # ArticulationEvent, StemStats::events, articulationPreview
src/export/production_midi.cpp                 # record the events; text of the preview
src/cli/main.cpp                               # --preview
tests/cmake/midi_export_preview.cmake          # cli.midi_export.articulation_preview_matches
docs/cli/README.md, docs/lab/reference/production/midi-production-export.md
```

**Structure Decision**: extend the existing exporter; no new module.

## Complexity Tracking

No violation.
