# Implementation Plan: MG-3081 zoom frame budget

**Branch**: `feat/g-pianoroll-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Measure the real window first, find the most expensive work of the widest frames, remove it without changing a pixel or a
drawing command, and hold the target with a named check.

## Technical Context

C++20, Qt 6 Widgets, software drawing, offscreen; test program in `mg_studio_tests`; no storage, network or sound.

## Constitution Check

- Qt-free core: the draw list stays in `mg_core` without Qt; drawing stays in the studio. Offline: yes. No violation.

## Design

- Test `gui.zoom_frame_budget`, program `zoom_frame_budget_check` (tests/tools/), registered in tests/performance.cmake,
  run alone (RUN_SERIAL). Window 1920x1080, Professional, Edit; roll with every pitch in view; Ctrl + wheel notches from
  zoom 1/4 out to the first level that holds all notes and back, 5 passes per run, one warm-up and 5 judged runs.
- Optimisation: chosen from the measurement and recorded in [research.md](research.md); limited to the per-note style of
  src/pianoroll/palette.cpp and the rectangle drawing: src/gui/pixel_fill.*, pianoroll_raster.cpp, velocity_lane.cpp and
  timeline_view.cpp. The draw list and its order do not change.
- Guards that must stay green with unchanged expected values: `core.pianoroll_*`, `test_layered_roll_raster`,
  `backlog.cap_0010.*`.
- Planted failures: a skipped zoom step; a slow frame.

## Project Structure

```text
tests/tools/zoom_frame_budget_check.cpp   new
tests/performance.cmake                   one test
src/pianoroll/palette.cpp, src/gui/pixel_fill.*, pianoroll_raster.cpp, velocity_lane.cpp, timeline_view.cpp   drawing cost
docs/lab/engineering/rounds/round3/performance/measured-results.md   the new measurement beside the old miss
```

No data model and no contract: nothing is stored and no interface is added.
