# Implementation Plan: MG-3061 Undo after a track switch keeps the active track

**Branch**: `feat/g-runs-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Proof first: a new slot `undoAfterTrackSwitchKeepsTrack` in tests/gui/test_layered_roll_focus.cpp (CTest
`test_layered_roll_focus`, the MG-413 focus tests) drives the real `LayeredRollWidget`, `LayeredRollEditor` and
`StudioDocument`: drag one note of track B, Alt+Down (to C, D is hidden), document Undo, then Redo. A test-local oracle
`undoKeptTrack(observed)` decides pass from the observed facts (song bytes before/after, active track in the layer model,
draw track and edit scope, count of active-track signals during Undo); two planted observations (active moved back to B;
edit not undone) must be refused. Reading the code: Undo emits `StudioDocument::changed`, the editor's `refresh()` calls
`TrackLayerModel::reconcile`, which keeps the active id; so no product change is expected. If the test fails, the fix
goes in src/gui/pianoroll_edit.cpp.

## Technical Context

**Language/Version**: C++20, Qt 6 Test | **Primary Dependencies**: mg_gui | **Storage**: none
**Testing**: CTest `test_layered_roll_focus` (QT_QPA_PLATFORM=offscreen) | **Target Platform**: Windows, Linux, macOS
**Project Type**: desktop GUI test | **Performance Goals**: under 5 s | **Constraints**: no new action or key; no
golden change | **Scale/Scope**: 1 test slot, 1 oracle helper

## Constitution Check

mg_core untouched (test is in the Qt studio suite). Offline. No new UI, so no IA catalogue entries. Spec folder of MG-413
untouched. Pass (pre and post design).

## Project Structure

```text
tests/gui/test_layered_roll_focus.cpp   new slot + oracle (only file changed unless the test finds a defect)
```

## Complexity Tracking

None.
