# Implementation Plan: Preview with more than 16 tracks

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The SoundFont player gives each track a seat (player number and channel). Tracks that would disturb each other get the next free channel; a second player is opened when 16 channels are not enough.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; the 15 entry points of the player table stay

**Storage**: none

**Testing**: CTest `test_fluidsynth_backend` with the recorded player table; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Performance Goals**: one player more for each 15 further pitched tracks; songs of today use one

**Constraints**: same samples for songs of today; Qt-free core; no network

**Scale/Scope**: as many tracks as a song may have

## Constitution Check

- I (native toolchains, Qt-free core): core code uses no Qt. Pass.
- II (offline, deterministic): seats depend on the order of the tracks only. Pass.
- III, IV (modules, MIDI correctness): no new module edge; the exported MIDI is not touched. Pass.
- V (test first): each case has a planted opposite; running is left to the final test run. Pass.
- VI (honest results): nothing is claimed about how it sounds. Pass.
- VII (privacy, provenance): no data stored or sent. Pass.

## Project Structure

```text
src/export/fluidsynth.cpp                # seats, several players, one factor
include/midigenesis/export/fluidsynth.h  # the description of render()
tests/unit/test_fluidsynth_backend.cpp   # cases with the recorded player table
```

**Structure Decision**: No new file and no new interface; every caller goes through the same render function (FR-005).
