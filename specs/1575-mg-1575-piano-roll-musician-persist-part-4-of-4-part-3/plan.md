# Implementation Plan: Get the last selection back

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The roll keeps a short history of finished selections. The command takes the newest one that still has notes and selects them by their numbers.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the view

**Primary Dependencies**: none new

**Storage**: none; view state only

**Testing**: CTest: `backlog.cap_0204.ac03_undo_selection_change`; written and compiled, not run in this build phase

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
include/midigenesis/pianoroll/select.h, src/pianoroll/select.cpp
src/gui/pianoroll_raster.*, src/gui/roll_resize_bar.*
tests/core_standalone/pianoroll_tools_check.cpp, tests/gui/test_layered_roll_tools.cpp
```
