# Implementation Plan: MG-414 Explicit multitrack edit

**Branch**: `worktree-agent-a3091436b3dde4677` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`edit.h/.cpp`): `multiTrackScope(song, order, chosen)` with exclusion reasons; `describeScope(song, scope)` and
`describeEdit(song, edit)` texts; `checkBulkConfirmation(edit, scope, confirmedToken)` (code
`pianoroll.scope_unconfirmed`). Core (`gesture.h/.cpp`): `selectAll(scene)`, `nudge(scene, dt, dp)`,
`changeVelocity(scene, dv)` - each one edit, clamped. Qt: `LayeredRollEditor` gains `setMultiTrack(chosen)`,
`setFocusMode()`, `confirmScope()`, `scopeDescription()`, confirmation check in `submit`, edit labels from
`describeEdit`; `LayeredRollWidget` shows the scope text as a banner (Overlay text) and in its accessible description,
handles Up/Down/Shift/Left/Right/+/-/Ctrl+A/Enter, and emits `scopeConfirmationRequested` / `scopeConfirmationRequired`.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX). **Dependencies**: mg_core pianoroll + core UndoHistory; Qt 6 Widgets.
**Storage**: none (transient chosen tracks and confirmation). **Testing**: `core.pianoroll_multiedit` (scope rules,
texts, confirmation rule, >= 1,000 randomized bulk edits with injected stale targets/locks, all-or-nothing, tracks
outside scope unchanged, exact undo via UndoHistory); `test_layered_roll_multiedit` (QTest: unconfirmed refused,
Enter confirms, bulk drag across two tracks, keyboard transpose/shift/velocity/select-all, undo exact, banner text).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Studio 2.0 locks/scope/stale before mutation; human control | Pass: sink checks confirmation + validateEdit before apply |
| VI Honest claims | Pass |

Recorded deviation (as MG-413): StudioDocument undo path, EditSink seam for MG-327.

## Project Structure

```text
include/midigenesis/pianoroll/edit.h, src/pianoroll/edit.cpp
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp
src/gui/pianoroll_edit.h/.cpp, src/gui/pianoroll_raster.h/.cpp
tests/core_standalone/pianoroll_multiedit_check.cpp, tests/pianoroll.cmake
tests/gui/test_layered_roll_multiedit.cpp
docs/round3/research/explicit-multitrack-edit.md, sources S505 (+S501, S502, S504 informs)
```

## Complexity Tracking

None.
