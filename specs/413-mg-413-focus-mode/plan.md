# Implementation Plan: MG-413 Focus mode

**Branch**: `worktree-agent-a3091436b3dde4677` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core: `include/midigenesis/pianoroll/edit.h` (EditScope, `focusScope`, NoteEdit, `validateEdit`, `applyEdit`,
`EditSink` seam) and `include/midigenesis/pianoroll/gesture.h` (`RollGesture`: press/move/release/cancel/delete,
selection, transient drag preview, refusal messages; focus uses `HitPolicy::ActiveTrackOnly` plus `Inspect` to explain
context notes). Qt: `LayeredRollWidget` gains mouse/key input forwarding to `RollGesture`, preview/selection drawing and
an `EditSink*`; new `src/gui/pianoroll_edit.{h,cpp}` with `LayeredRollEditor` (QObject) that owns the layer model,
rebuilds the scene on `StudioDocument::changed`, and implements `EditSink` by recomputing the current scope and calling
`StudioDocument::apply(edit.label(), applyEdit)` - one undo step per gesture. Not added to MainWindow.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX). **Dependencies**: mg_core pianoroll; Qt 6 Widgets (widget, editor).
**Storage**: none new (undo history of StudioDocument; MG-327 later). **Testing**: `core.pianoroll_focus` (Qt-free:
2,000+ randomized gestures, inactive tracks byte-identical; validation refusals; clamping; one edit per gesture);
`test_layered_roll_focus` (QTest mouse/key events on the widget with a StudioDocument: drag = 1 change, undo exact,
Escape = 0 changes, context click refused, Delete). **Target**: Windows x64, offscreen Qt platform in tests.
**Constraints**: drag writes nothing until release; mg_core Qt-free.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: scope, edits, validation and gestures in mg_core |
| V Test-first | Pass: red-phase log |
| Studio 2.0: locks/scope/stale checks precede every mutation | Pass: validateEdit + current-scope token check in the sink |
| VI Honest claims | Pass: automated input only; no user-study claim |

Post-design re-check: pass. Deviation (recorded, lead-approved direction): edits use StudioDocument undo, not yet the
durable workspace revision path (MG-327 seam).

## Project Structure

```text
include/midigenesis/pianoroll/edit.h, src/pianoroll/edit.cpp
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp
src/gui/pianoroll_raster.h/.cpp        # input forwarding, preview + selection drawing, sink
src/gui/pianoroll_edit.h/.cpp          # LayeredRollEditor: document <-> scene/layers, EditSink
tests/core_standalone/pianoroll_focus_check.cpp, tests/pianoroll.cmake
tests/gui/test_layered_roll_focus.cpp
docs/round3/research/focus-mode.md, sources S502, S504
```

## Design

- Press: focus policy hit test, candidates filtered to the scope. None editable -> inspection: context note gives
  `pianoroll.ghost_not_editable` ("Note n belongs to track t (context). Make track t active to edit it."); locked note
  -> `pianoroll.note_locked`; empty scope -> `pianoroll.no_edit_scope` with the exclusion reason; empty space clears
  the selection (unless additive).
- Drag: threshold 3 px; deltas from `firstTickAtX` / `pitchAtY` differences, clamped over the selection (start >= 0,
  pitch 0..127, duration >= 1); preview only.
- Release: non-zero delta -> one `NoteEdit` (targets = selection with track IDs from the scene, scope token);
  otherwise selection change only.
- Delete: one Delete edit of the selection.
- Sink: recompute scope (song + layers); `validateEdit` (typed code) then `StudioDocument::apply`.

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Separate gesture controller in core | Randomized Qt-free proof of the acceptance and reuse by MG-414/415 | Logic in widget event handlers (untestable in core-only preset) |
