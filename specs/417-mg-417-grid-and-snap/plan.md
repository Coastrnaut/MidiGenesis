# Implementation Plan: MG-417 Grid and snap

**Branch**: `worktree-agent-ac7c9ba5d07f9f204` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/snap.h`, `src/pianoroll/snap.cpp`, Qt-free, integer only): `GridDivision`
(Bar/Beat/Note, denominator, tuplet n:m, dotted; `validate`, `label`), `gridStep` (reduced rational ticks per bar of
the meter map), `gridPosition(bar, k)` = barStart + floor(k * num / den) (clamped to the next bar start), `gridFloor`,
`gridNext`, `snapTick` (nearest, ties earlier), `SnapSettings` + `snapActive(override)`, `divisionLines` (sub-beat
lines bounded by width and min 4 px), `quantizePreview` (read-only) and `quantizeEdit`.
Edit path (`edit.h/.cpp`): new `EditKind::Timing` with `std::vector<NoteTiming> timings` (noteId, start, duration;
one per target, same order); validation (count/order match, start >= 0, duration >= 1, end <= kMaxTick, not all
unchanged) and all-or-nothing apply; label "Quantize N notes".
Gesture (`gesture.h/.cpp`): `setSnap(SnapSettings, const TimeMap*)`, `setSnapOverride(bool)`; `move` snaps the
pressed note's start (Move) or end (Resize, at least one grid step) from the total displacement; `nudgeGrid(scene,
steps)` moves by grid positions of the first selected note.
Qt (`pianoroll_raster.*`): `setSnapSettings`, `snapSettings`, Alt modifier per mouse event -> override; division lines
in the Grid layer; Left/Right use `nudgeGrid` when snapping is active; quantize: `previewQuantize(options)` (dashed
overlay outlines + summary in the accessible description), `applyQuantize()` (one edit through the EditSink),
`cancelQuantize()`; preview discarded on scene change. `setGridText` reflected in the accessible description.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX); Qt 6 Widgets for the view.
**Primary Dependencies**: MG-408 grid/viewport, MG-413/414 edit and gesture path, TimeMap meter map.
**Storage**: none (view state); song changes only via EditSink.
**Testing**: `core.pianoroll_snap` (oracle positions for 18 divisions x 8 mixed-meter bars, brute-force every tick,
idempotence, 10,000-step round trips, snapped drags with 2,000 intermediate moves, override, nudgeGrid, quantize
preview/apply/undo/lock/stale/bad-range refusals); `test_layered_roll_snap` (offscreen: snapped drag lands on grid,
Alt bypass, Left/Right grid nudge, quantize preview read-only then apply one undo step, division lines drawn, text).
**Constraints**: Qt-free core, integer arithmetic, no network/files; existing focus/multitrack/overlap tests unchanged.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass (red-phase log) |
| Human control / transactional edits | Pass: preview read-only; apply = one validated edit, one undo step |
| VI Honest claims | Pass: automated tests only |

## Project Structure

```text
include/midigenesis/pianoroll/snap.h, src/pianoroll/snap.cpp
include/midigenesis/pianoroll/edit.h, src/pianoroll/edit.cpp (EditKind::Timing)
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp (snap in move, nudgeGrid)
src/gui/pianoroll_raster.h/.cpp
tests/core_standalone/pianoroll_snap_check.cpp, tests/pianoroll.cmake, tests/gui/test_layered_roll_snap.cpp
docs/round3/research/grid-and-snap.md, sources S562, S563
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
