# Implementation Plan: Resize a note with clicks only

**Branch**: `feat/b1000-studio-edit-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Four small buttons at the right end of the editor tab row call one new slot of the layered roll. The slot runs the existing
keyboard resize (`RollGesture::resizeEdge`), so limits, locks, snapping and the single history step are the same code.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Primary Dependencies**: `LayeredRollWidget`, `RollGesture::resizeEdge` (MG-421), `QTabWidget::setCornerWidget`
**Storage**: N/A
**Testing**: `backlog.r8_222.ac01` (slot `clickResizeMatchesSnappedDrag` of `test_layered_roll_move`), slot
`resizeButtonsInTheEditPage` of a studio window test, and an extension of `escapeAndFocusLossRestoreOriginal`
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application
**Performance Goals**: one edit per click, as for a key press
**Constraints**: no added height at 1280x720; no new shortcut
**Scale/Scope**: 1 slot, 1 small widget, 1 place in the shell

## Constitution Check

*GATE: passed before research and again after design.*

- Song safety: the edit goes through the roll's edit sink with its lock checks; one undo step.
- Accessibility: names, Tab focus, text beside the arrow (not colour).
- Core stays Qt-free: no core change. Offline: nothing is contacted.

No violation to justify.

## Project Structure

```text
src/gui/pianoroll_raster.h/.cpp                slot resizeSelection(bool endEdge, int steps)
src/gui/roll_resize_bar.h/.cpp                 the four buttons and their state
src/gui/studio_shell.h/.cpp                    corner of the editor tabs; hidden while the single-track roll is in front
tests/gui/test_layered_roll_move.cpp           click against drag, history, locks, limits; cancelled drags
tests/gui/test_studio_shell.cpp                the buttons in the real window (or the nearest shell test)
docs/lab/engineering/rounds/round3/ux/capability-map.md   rows for the new object names
```

**Structure Decision**: a widget of its own, so the buttons can be tested without the whole window.

## Complexity Tracking

None.
