# Implementation Plan: Section clips start with the bend in force

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The clip writer already walks over the events before the clip and keeps program and controllers. It now also keeps the last bend and the last channel pressure
and writes them at the clip's first tick when they are not at rest.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `export.smf_pack_clips` (new rows: `clips_bend`, a planted wrong value); written and compiled, not run in this build phase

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
include/midigenesis/export/production_midi.h   # ClipStartState in ClipRecord
src/export/production_midi.cpp                 # clipSmf, stems.json
tests/export/smf_contract/*                    # case, expected facts, planted value, driver reads start_state, bend and program
docs/lab/reference/production/midi-production-export.md
```

**Structure Decision**: extend the existing exporter; no new module.

## Complexity Tracking

No violation.
