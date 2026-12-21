# Implementation Plan: MG-2966 piano roll additions

**Branch**: `feat/g-pianoroll-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The nine behaviours exist. One new test program, `tests/gui/test_roll_additions.cpp`, drives them with real mouse and key
events in the roll and strip of the real studio window. Program code changes only where a check finds a gap.

## Technical Context

C++20, Qt 6 Widgets, offscreen platform; test runner `mg_studio_tests`; no storage, network or sound device. No timing.

## Constitution Check

- Qt-free core: no core change. Offline: the window runs with no provider. Locks and undo: checked, not changed.
- Evidence: every named behaviour has its own check and its own planted failure. No violation.

## Design

- Test `gui.roll_additions` runs the program `test_roll_additions`; slots: `cues`, `lasso`, `keyboardCursor`,
  `overlapPicker`, `gestureUndo`, `zoomAndFit`, `guides`, `drumLanes`, `keyboardStrip`.
- A `Rig` opens a `MainWindow` (Studio 2.0, Professional, Edit) with a fixture song: a lead with a stacked pair, a context
  part, a drum part on channel 10 and a chord; the lead is the active track.
- Pointer positions are computed from the roll's own viewport after it was set, so the window size does not matter.
- Planted failures: one throwaway patch switches off all nine behaviours; all nine slots must fail; the patch is reverted.

## Project Structure

```text
tests/gui/test_roll_additions.cpp     new
tests/qt/CMakeLists.txt               one test
specs/2966-mg-2966-additions-mg-411/  this folder
```

No data model and no contract: nothing is stored and no interface is added.
