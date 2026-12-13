# Implementation Plan: Time range, swing inside it, and better new notes

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The gesture object gets a time range and the last edited length. The quantise preview gets a swing amount and a range. A second ramp goes by note order. The roll can play the dragged note through the same output as the keyboard strip.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the view

**Primary Dependencies**: none new

**Storage**: none; view state only

**Testing**: CTest: `backlog.cap_0193.ac01_shift_arrow_extends_over_empty_bars`, `backlog.cap_0193.ac02_swing_quantise_window`, `backlog.cap_0193.ac04_velocity_ramp_time_vs_note_order`, `backlog.cap_0193.ac06_new_note_reuses_last_length`, `backlog.cap_0193.ac08_moved_note_uses_track_timbre`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application

**Performance Goals**: no added work per drawn frame beyond the visible notes

**Constraints**: the roll looks and acts as before until the feature is used

**Scale/Scope**: songs up to the limits of the roll

## Constitution Check

- I (native toolchains, Qt-free core): the rules are in the Qt-free core, only drawing and input in Qt. Pass.
- II (offline, deterministic): no network; the same input gives the same result. Pass.
- III, IV (modules, MIDI correctness): notes change only through the checked edit path, as one undo step. Pass.
- V (test first): the tests above, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is shown is what is written. Pass.
- VII (privacy, provenance): nothing is stored or sent. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp
include/midigenesis/pianoroll/snap.h, src/pianoroll/snap.cpp
include/midigenesis/pianoroll/velocity.h, src/pianoroll/velocity.cpp
src/gui/pianoroll_raster.*, src/gui/pianoroll_edit.*, src/gui/roll_resize_bar.*, src/gui/velocity_lane.*, src/gui/studio_shell.cpp
tests/core_standalone/pianoroll_tools_check.cpp, tests/gui/test_layered_roll_tools.cpp
```
