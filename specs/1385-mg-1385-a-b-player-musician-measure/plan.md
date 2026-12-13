# Implementation Plan: How a measurement moves through the sections

**Branch**: `feat/b1000-studio-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Cut each compared version into one small song per section and measure the chosen metrics on each with the existing registry. The panel gets a second table with one row per metric and version and one column per section, and a small drawing with gaps for the focused metric.

## Technical Context

**Language/Version**: C++20 (MSVC)

**Primary Dependencies**: Qt 6 Widgets for the panels only; every rule and calculation is Qt-free

**Storage**: nothing is stored

**Testing**: Qt Test (offscreen) and Qt-free check programs; written, run deferred to the final test run

**Target Platform**: Windows x64; the code holds no platform branch

**Project Type**: desktop application

**Performance Goals**: no noticeable wait in the studio window; measuring runs when the musician compares or changes the choice, for small cuts only

**Constraints**: offline; read only; the existing comparison and its fingerprint stay byte-identical

**Scale/Scope**: up to 8 metrics, 9 versions and the sections of one song

## Constitution Check

- I (native toolchains): C++ only, in existing targets. Pass.
- II (offline, deterministic core): no provider call; equal input gives equal output. Pass.
- III (modules): rules and calculations in `mg_core`, widgets in the studio library. Pass.
- IV (MIDI correctness, locks): the source songs are only read; the cut copy clips notes at the section's end. Pass.
- V (test first): tests are written with the code; the run is deferred by the owner's rule of 2026-12-12. Pass, run open.
- VI (honest results): unmeasured entries carry the registry's own reason; no score or rank is added. Pass.
- VII (privacy, provenance): nothing leaves the computer. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/analysis/section_trajectory.h      # section cut, entries of one song
src/analysis/section_trajectory.cpp
include/midigenesis/orchestration/compare_metrics.h    # trajectories for the compared columns
src/orchestration/compare_metrics.cpp
src/gui/compare_metrics_panel.h/.cpp                   # section table, drawing, choice
tests/gui/test_compare_metrics_panel.cpp               # sectionTrajectoryUnmeasured
tests/qt/CMakeLists.txt                                # registers gui.compare_metrics.section_trajectory_unmeasured
```

**Structure Decision**: the cut and the measuring are a new small analysis file, the loading of versions goes beside the comparison, the table into the existing panel.

## Complexity Tracking

No violation.
