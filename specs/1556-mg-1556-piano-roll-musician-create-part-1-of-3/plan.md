# Implementation Plan: See a crescendo before it is applied

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The lane already computes the new values while a ramp is drawn. It now also writes them beside the bars, gives them as a list, and can hold a ramp made with the keyboard until Enter or Escape.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the view

**Primary Dependencies**: none new

**Storage**: none; view state only

**Testing**: CTest: `backlog.cap_0192.ac01_crescendo_preview_single_undo`; written and compiled, not run in this build phase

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
include/midigenesis/pianoroll/velocity.h, src/pianoroll/velocity.cpp
src/gui/velocity_lane.*
tests/core_standalone/pianoroll_tools_check.cpp, tests/gui/test_layered_roll_tools.cpp
```
