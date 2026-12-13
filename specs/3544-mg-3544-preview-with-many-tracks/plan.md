# Implementation Plan: Preview with more than 16 tracks

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The SoundFont player gives each track a channel. Tracks that would change each other's sound get the next free one; FluidSynth is opened with more channels when 16 are not enough.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; the 15 required functions of FluidSynth stay, one optional function is added (drum channels)

**Storage**: none

**Testing**: CTest `test_fluidsynth_backend` with the recorded player table; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Performance Goals**: one player and one load of the SoundFont for every song

**Constraints**: same samples for songs of today; Qt-free core; no network

**Scale/Scope**: up to 256 different sounds at once

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): channels depend on the order of the tracks only. Pass.
- III, IV (modules, MIDI correctness): no new module edge; the exported MIDI is not touched. Pass.
- V (test first): each case has a planted opposite; running is left to the final test run. Pass.
- VI (honest results): nothing is claimed about how it sounds. Pass.
- VII (privacy, provenance): no data stored or sent. Pass.

## Project Structure

```text
src/export/fluidsynth.cpp                # a channel for each sound, one factor
include/midigenesis/export/fluidsynth.h  # the description of render(), nameFor()
tests/unit/test_fluidsynth_backend.cpp   # cases with the recorded player table
```

**Structure Decision**: No new file; `nameFor` beside `name` for the records of renders; every caller goes through the same render function (FR-005).
