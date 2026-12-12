# Implementation Plan: Compare two songs by beats or by time

**Branch**: `feat/b1000-studio-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Give the timeline read model a copy whose places are in time (a fixed number of units per second, from the exact tempo map). The timeline view draws, scrolls and zooms on that copy in the time view and translates a chosen place back to the bar of the original. The compare panel sets one axis for both views and for the marks between them.

## Technical Context

**Language/Version**: C++20 (MSVC)

**Primary Dependencies**: Qt 6 Widgets for the panels only; every rule and calculation is Qt-free

**Storage**: nothing is stored

**Testing**: Qt Test (offscreen) and Qt-free check programs; written, run deferred to the final test run

**Target Platform**: Windows x64; the code holds no platform branch

**Project Type**: desktop application

**Performance Goals**: no noticeable wait in the studio window; a switch rebuilds two display copies and redraws

**Constraints**: the beat view's drawing stays identical; places are integers from exact microseconds

**Scale/Scope**: two songs, up to the existing note limit

## Constitution Check

- I (native toolchains): C++ only, in existing targets. Pass.
- II (offline, deterministic core): no provider call; equal input gives equal output. Pass.
- III (modules): rules and calculations in `mg_core`, widgets in the studio library. Pass.
- IV (MIDI correctness, locks): no note is changed; only a display copy is made. Pass.
- V (test first): tests are written with the code; the run is deferred by the owner's rule of 2026-12-12. Pass, run open.
- VI (honest results): the axis is named in text. Pass.
- VII (privacy, provenance): nothing leaves the computer. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/timeline/time_axis.h      # places in time, both directions, retimed copies
src/timeline/time_axis.cpp
include/midigenesis/timeline/hierarchy.h      # read model: a copy with other places
src/timeline/hierarchy.cpp
src/gui/timeline_view.h/.cpp                  # axis mode
src/gui/timeline_compare_panel.h/.cpp         # choice, marks, text
tests/gui/test_timeline_compare_panel.cpp     # beatAndTimeViews
tests/qt/CMakeLists.txt                       # registers gui.timeline_compare.beat_and_time_views
```

**Structure Decision**: a small Qt-free file for the time copy beside the read model; a mode in the existing view; a choice in the existing panel.

## Complexity Tracking

No violation.
