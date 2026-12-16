# Implementation Plan: A single-track MIDI file for hardware

**Branch**: `feat/b1000-midi-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A new function joins the tracks of a MIDI file into one, after checking that no note would change. `export --format-0` writes the result as an extra file of the
bundle.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: the files named in the contract

**Testing**: CTest: `core.midi_format0` (new, the function), `cli.export_format0` (new, the command and the independent reader); written and compiled, not run in this build phase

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
include/midigenesis/midi/smf.h        # joinTracks
src/midi/smf.cpp
include/midigenesis/export/package.h  # BundleOptions::format0Midi
src/export/package.cpp
src/cli/main.cpp                      # --format-0
tests/core_standalone/midi_format0_check.cpp, tests/cmake/export_format0.cmake
docs/cli/README.md
```

**Structure Decision**: extend the existing exporter; no new module.

## Complexity Tracking

No violation.
