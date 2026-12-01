# Implementation Plan: MG-420 Note creation

**Branch**: `worktree-agent-ac7c9ba5d07f9f204` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Edit path (`edit.h/.cpp`): `EditKind::Create` with `std::vector<NewNote> creations` (trackId, start, duration,
pitch, velocity) and no targets; validation: scope token, non-empty, each track exists / in scope / not locked,
start >= 0, duration >= 1, end <= kMaxTick, pitch 0..127, velocity 1..127 (`pianoroll.create_out_of_range`,
`pianoroll.track_missing`, `pianoroll.out_of_scope`, `pianoroll.track_locked`); apply: `song.allocateId()` per note,
insert, canonical order; label "Create 1 note in 1 track".
Gesture (`gesture.h/.cpp`): `RollTool {Select, Draw}`, `setTool`, `tool()`, `setActiveTrack(StableId)` (the drawing
target), `defaultVelocity()`/`setDefaultVelocity`; in Draw mode a press on empty space (no candidate under the
pointer) starts `State::Drawing` with a `DrawPreview` (start = gridFloor or raw tick, default length = grid step or
one beat, pitch = pitchAtY, velocity = default); refusals when the active track is not in the scope (reason from the
scope exclusions: track_locked, hidden, not_editable, ...); move lengthens; release -> one Create edit; cancel ->
none; `drawPreview()`; `createAtCursor(scene)` (Ctrl+Enter) one Create edit; selecting a note by press updates the
default velocity.
Qt (`pianoroll_raster.*`): B toggles the tool (mode text "Draw tool: click to add a note to track N"), Ctrl+Enter,
the preview is drawn (Overlay, dashed) while drawing; focus loss / Escape cancel; LayeredRollEditor passes the active
track to the widget; applied edits go through `submit` (StudioDocument one undo step).

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets. Tests: `core.pianoroll_create` (edit validation/apply/undo, randomized >= 2,000
draw gestures with random locks/visibility and lock-at-apply races: completed -> exactly one Create of one note,
cancelled -> none, never into locked/hidden/context tracks; defaults; Ctrl+Enter path) and `test_layered_roll_create`
(B toggles, click -> one document change, drag length, Escape/focus loss cancel, locked track refused, undo exact).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Transactional edits / locks | Pass: one validated edit per gesture via EditSink; lock re-checked at apply |
| VI Honest claims | Pass |

## Project Structure

```text
include/midigenesis/pianoroll/edit.h, src/pianoroll/edit.cpp (EditKind::Create)
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp (Draw tool)
src/gui/pianoroll_raster.*, src/gui/pianoroll_edit.cpp
tests/core_standalone/pianoroll_create_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_create.cpp
docs/round3/research/note-creation.md, sources S568, S569
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
