# Implementation Plan: Exact values, a way back, and a snap switch

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small history of views is kept by the roll. The exact velocity uses the edit of the velocity lane. The switch changes the snap setting that all gestures read. The preview gives a line with a reason per moving note. Three criteria hold already and get a test.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the view

**Primary Dependencies**: none new

**Storage**: none; view state only

**Testing**: CTest: `backlog.cap_0199.ac01_extend_vs_section_jump_distinct`, `backlog.cap_0199.ac02_overlap_picker_cancel_no_change`, `backlog.cap_0199.ac03_set_selection_velocity_value`, `backlog.cap_0199.ac04_zoom_history_back_to_fit`, `backlog.cap_0199.ac05_snap_switch_off_for_all_gestures`, `backlog.cap_0199.ac06_trackpad_zoom_anchor`, `backlog.cap_0199.ac07_transform_preview_reasons`; written and compiled, not run in this build phase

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
include/midigenesis/pianoroll/navigation.h, src/pianoroll/navigation.cpp
include/midigenesis/pianoroll/snap.h, src/pianoroll/snap.cpp
src/gui/pianoroll_raster.*, src/gui/pianoroll_edit.*, src/gui/roll_resize_bar.*
tests/core_standalone/pianoroll_tools_check.cpp, tests/gui/test_layered_roll_tools.cpp
```
