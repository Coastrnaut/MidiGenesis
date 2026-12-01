# Implementation Plan: MG-421 Move and resize

**Branch**: `worktree-agent-af14609098ad1970f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Builds on the MG-413..MG-420 gesture controller (`mg::roll::RollGesture`), which already previews body moves and
end-edge resizes and submits one `NoteEdit` per completed gesture to an `EditSink`.

Edit path (`edit.h/.cpp`): new `EditKind::ResizeStart` (appended, existing values unchanged): `deltaTick` is added to
each target's start and subtracted from its length (end fixed); undo label "Resize start of N notes". For `Resize` and
`ResizeStart` a resulting length below one tick is refused with the new code `pianoroll.edit_nonpositive_length`
(checked before the generic range check, song unchanged); every other range violation keeps
`pianoroll.edit_out_of_range`. Scope token, IDs, owning track, track and note locks are validated exactly as before.

Hit testing (`hittest.h/.cpp`): `HitPart::ResizeStart` (appended). Notes at least `kStartHandleMinWidthPx` (8) wide get
a 4 px start handle and a 4 px end handle; narrower notes keep the existing rule (end handle of `min(4, w/2)` px when
`w >= 2`). `kStartHandleMinWidthPx` and the handle widths are checked with `static_assert`.

Gesture (`gesture.h/.cpp`):
- `DragPreview` gains `Axis axis` (`None`, `Time`, `Pitch`) describing an active constraint.
- `setConstrain(bool held)`: while a Move drag is previewed and the constraint is held, the axis with the larger
  absolute pixel displacement since the press wins (ties: Time) and the other delta is zero; recomputed on every move
  from the total displacement (never accumulated).
- Press on a `ResizeStart` part -> `EditKind::ResizeStart`; drag: `dt` from the pointer, snapped so the pressed note's
  start lands on the grid (`snapTick`), clamped so every selected note keeps at least one tick (one grid step for the
  pressed note when snapping: the snapped start is at most the last grid position before its end) and no start
  becomes negative.
- `preSelection_` is recorded at press; public `cancel()` restores it when a note press or drag was in progress
  (Pressed/Dragging) and returns whether the selection changed; completed releases use a private `reset()` that keeps
  the gesture's selection. `syncSelection()` (song change) cancels a press/drag first.
- `resizeEdge(scene, ResizeEdgeKey{start|end}, int steps)` keyboard path: one grid step of the anchor's edge (anchor:
  earliest start, ties lowest ID) with snapping, one beat without; one edit or a refusal; never below one tick.
- `describePreview(const DragPreview&)`: "Move 3 notes: +480 ticks, -2 semitones, time only" / "Resize end of 2 notes:
  +120 ticks" / "Resize start of 1 note: -240 ticks".

Qt (`pianoroll_raster.*`): mouse tracking on; hover over a handle sets `Qt::SizeHorCursor` and the status text "Drag to
change the start/end"; `mouseMoveEvent` passes Shift as the constraint; during a drag the status text and accessible
description carry `describePreview`; Escape and focus loss call `cancel()` (now restoring the selection; emits
`selectionChanged` when it changed); Alt+Shift+Left/Right resize the end edge and Alt+Ctrl+Left/Right the start edge
(handled before the Ctrl selection keys). Edits keep going through `handle()` -> `EditSink::submit` ->
`StudioDocument::apply` (one undo step; one workspace version in `--workspace` mode).

Separate scoped commit (lead request, after MG-416 and MG-520 are on main): `TransportAuditionOutput`, an
`mg::roll::AuditionOutput` that forwards the layered-roll keyboard's noteOn/noteOff to the MG-520 `KeyAuditioner`
(shared `TransportService`, instrument-preview owner); noteOff of the sounding pitch releases; the KeyAuditioner's own
stop paths (another owner, app deactivation, destruction) keep working; the MG-416 KeyAudition state machine keeps its
release/focus-loss/hide guarantees. Tested with the logical transport only (no device claims).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX. **Primary Dependencies**: mg_core (Qt-free), Qt 6 Widgets for the view.
**Testing**: CTest. `core.pianoroll_move` (Qt-free, new): ResizeStart validate/apply/undo, nonpositive-length code,
hit parts with the 8 px rule against a brute-force oracle, constraint axis property (>= 2,000 random drags),
start-handle end-fixed property, randomized cancel driver (>= 2,000: song bytes and selection identical, no edit),
randomized lock/length driver (>= 2,000: no applied edit changes locked notes/tracks or leaves length < 1, lock races
refused at apply), keyboard edge resize equals the one-step drag. `test_layered_roll_move` (Qt widget): Shift-constrained
drag through the document, start handle drag, Escape and focus loss leave revision/undo count unchanged and restore the
selection, hover cursor, Alt+Shift/Alt+Ctrl keys. Existing `core.pianoroll_*` and `test_layered_roll*` stay green.
**Target Platform**: Windows x64. **Constraints**: no write per pointer event; UI thread only paints/handles input.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core (gesture, hit test, validation in mg_core) | Pass |
| V Test-first (red log before implementation) | Pass |
| Transactional edits / locks (one validated edit per gesture via EditSink; locks re-checked at apply) | Pass |
| Offline (no network, no new persistence) | Pass |
| VI Honest claims (logical transport only for the audition bridge; no listening claims) | Pass |

## Project Structure

```text
include/midigenesis/pianoroll/{edit,hittest,gesture}.h, src/pianoroll/{edit,hittest,gesture}.cpp
src/gui/pianoroll_raster.{h,cpp}
tests/core_standalone/pianoroll_move_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_move.cpp
docs/round3/research/move-and-resize.md; sources S610, S611
(audition bridge commit) src/gui/roll_audition_bridge.{h,cpp}, tests/gui/test_layered_roll_audition_bridge.cpp
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
