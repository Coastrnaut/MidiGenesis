# Implementation Plan: MG-423 Velocity lane

**Branch**: `worktree-agent-af14609098ad1970f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Edit path (`edit.h/.cpp`): `EditKind::VelocityValues` (appended) with `std::vector<NoteVelocity> velocities`
(noteId, velocity) paired 1:1 with `targets` (`pianoroll.edit_velocity_mismatch` otherwise); values outside 1..127 ->
`pianoroll.velocity_out_of_range`; no value changes -> `pianoroll.edit_noop`; label "Set velocity of N notes in M
tracks". IDs, owning tracks, scope token and locks validated as for every edit; only `velocity` is written.

Core (`include/midigenesis/pianoroll/velocity.h`, `src/pianoroll/velocity.cpp`, Qt-free):
- Lane mapping: `laneY(v, h)` and `laneValueAt(y, h)` for v in 1..127 over a lane of height h (exact integer
  rounding, monotonic, `laneValueAt(laneY(v,h),h) == v` when h >= 127).
- `velocityBars(scene, order, vp, scope, selected)`: one `VelocityBar {noteId, trackId, x, velocity, editable,
  selected, context}` per visible note whose x is inside the viewport; `velocityBarAt(bars, x)`: the editable bar
  within `kVelocityHitPx` (3) of x, preferring selected, then nearer, then lower note ID.
- `velocityDelta(scene, targets, delta, perNote)`: per-note new values: group mode limits delta to
  [1 - min, 127 - max]; perNote clamps each to 1..127.
- `rampVelocities(scene, targets, t0, v0, t1, v1)`: notes with start between t0 and t1 inclusive get
  `v0 + round((v1 - v0) * (start - t0) / (t1 - t0))` (half away from zero, exact integer arithmetic; t0 == t1 -> v1),
  clamped to 1..127.
- `velocityEdit(targets, values, scopeToken)` builds the edit (only changed notes are targets).
- `VelocityLaneGesture`: press on a bar (drag) or with ramp modifier (line); `move` previews (no writes);
  `release` -> at most one edit; `cancel` -> none; `preview()` values; `describe()` status text.
- `VelocityAudition`: single-voice audition over `AuditionOutput` (MG-416 seam): `play(pitch, velocity)` re-triggers
  (note-off then note-on) only when pitch or velocity changes; `stop()`; destructor stops.

Qt: `src/gui/velocity_lane.{h,cpp}` `VelocityLaneWidget` attached to a `LayeredRollWidget` (follows its viewport,
scene, layer order, scope and selection; submits through the roll's edit path via a new
`LayeredRollWidget::submitEdit(const NoteEdit&)` that uses the same `handle()`), with `setAuditionOutput`. Bars:
selected = solid + thick outline, editable = solid, context = diagonal pattern; the accessible description states the
count, selection and velocity range. Keys: Up/Down (+-1, Shift +-10), R (ramp), Home/End (bar focus), Escape (cancel);
Alt during a drag = per-note clamping; Shift+drag on empty lane space = ramp line. Focus loss / hide / destruction
cancel and stop audition. Not wired into MainWindow.

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets. Tests: `core.pianoroll_velocity` (edit validation incl. locks and identity;
mapping round trip at heights 32..400; bars against a brute-force oracle; randomized >= 2,000 drags group/per-note and
ramps against an independent oracle, bounds and identity; audition event sequences with a recording output; keyboard
steps and ramp; undo exact) and `test_velocity_lane` (drag to the top -> 127 as one document change, group drag keeps
differences, Alt per-note, Escape and focus loss cancel, ramp line, keys, recording audition: note-on on press,
re-trigger on change, note-off at the end).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Transactional edits / locks (one edit via the roll's EditSink) | Pass |
| Offline / no persistence | Pass |
| VI Honest claims (recording audition output; no listening claims) | Pass |

## Project Structure

```text
include/midigenesis/pianoroll/{edit,velocity}.h, src/pianoroll/{edit,velocity}.cpp
src/gui/velocity_lane.{h,cpp}, src/gui/pianoroll_raster.{h,cpp} (submitEdit, scene accessor)
tests/core_standalone/pianoroll_velocity_check.cpp, tests/pianoroll.cmake, tests/gui/test_velocity_lane.cpp
docs/round3/research/velocity-lane.md; sources S614, S615
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
