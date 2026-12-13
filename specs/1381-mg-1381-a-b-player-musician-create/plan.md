# Implementation Plan: Choose what a switch between A and B keeps: the bar or the time

**Branch**: `feat/b1000-studio-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add a second switching rule beside today's tick rule in the A/B playback plan (Qt-free core), keep the chosen rule in the
A/B controller, and offer it in the A/B panel as a labelled choice list.

## Technical Context

**Language/Version**: C++20 (MSVC)

**Primary Dependencies**: Qt 6 Widgets for the panel only; the rule itself is Qt-free

**Storage**: none (the choice lives as long as the studio window)

**Testing**: Qt Test, offscreen, with the synthetic render backend; written, run deferred to the final test run

**Target Platform**: Windows x64; the code holds no platform branch

**Project Type**: desktop application

**Performance Goals**: no extra render; a switch does the same work as today

**Constraints**: offline; today's rule stays bit for bit; one sound source at a time

**Scale/Scope**: one core function, one controller setting, one list in the panel

## Constitution Check

- I (native toolchains): C++ only, in existing targets. Pass.
- II (offline, deterministic core): the rule is a pure function of two songs and a position. Pass.
- III (modules): the rule in `mg_core`, widgets in the studio library. Pass.
- IV (MIDI correctness): no file or note is changed. Pass.
- V (test first): tests are written with the code; the run is deferred by the owner's rule of 2026-12-12. Pass, run open.
- VI (honest results): limits that moved a landing are named in the status sentence. Pass.
- VII (privacy): nothing is stored or sent. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/export/ab_audition.h     # AbAlignment, planElapsedSwitch
src/export/ab_audition.cpp
src/gui/ab_audition_controller.h/.cpp        # setAlignment, alignment, used by switchTo
src/gui/ab_audition_panel.h/.cpp             # the list "Keep when switching"
tests/gui/test_ab_audition.cpp               # alignmentModeKeptOnReturn and edge cases
tests/qt/CMakeLists.txt                      # registers gui.ab_audition.alignment_mode_kept_on_return
docs/lab/engineering/rounds/round3/ux/keyboard.md   # the new access key
```

**Structure Decision**: extend the existing A/B player files; no new file.

## Complexity Tracking

No violation.
