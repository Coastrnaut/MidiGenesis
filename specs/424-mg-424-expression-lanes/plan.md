# Implementation Plan: MG-424 Expression lanes

**Branch**: `worktree-agent-af14609098ad1970f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/expression.h`, `src/pianoroll/expression.cpp`, mg_core):
- `LaneKind {Sustain, Controller, PitchBend, ChannelPressure, Articulation}`; `ExpressionLane {kind, controller}` with
  `name()`, `minValue()`, `maxValue()`; factories; `checkLane()` uses `exporter::isReservedController` (single
  authority) plus 0..119 -> `pianoroll.controller_reserved` / `pianoroll.controller_out_of_range`.
- `laneMatches(lane, ControlEvent)`, `laneEvents(track, lane)`; mapping `expressionY` / `expressionValueAt`.
- `drawLine(lane, t0, v0, t1, v1, next)`: ticks t0, next(t0), ... <= t1 plus t1; values interpolated (round half away
  from zero), clamped; sustain thresholded (>= 64 -> 127 else 0); consecutive equal values collapsed.
- `ExpressionEdit {trackId, lane, from, to, points, scopeToken}` (replace the lane's events in [from, to) by points;
  empty points = erase); `drawEdit` / `eraseEdit` builders; `validateExpressionEdit` (track, scope token, scope, lock,
  lane policy, span, strictly increasing points inside the span, value range, no-op) and `applyExpressionEdit`
  (removes matching events in the span, inserts points, stable sort of controls only by (tick, type) as
  `Track::sortEvents`, notes and other events untouched); `canonicalControls(track)` check helper.
- Articulation: `EditKind::ArticulationSet` (appended) + `NoteEdit::articulation`; validated like other note edits,
  no-op when all targets already have it; only articulation changes.
- `EditSink::submitExpression(const ExpressionEdit&, const EditScope&)` (default: `pianoroll.expression_unsupported`).

Qt: `LayeredRollEditor::submitExpression` validates against the current scope and applies via one
`StudioDocument::apply` (label "Draw CC 11 on track N" / "Erase ..."); `LayeredRollWidget::submitExpression`,
`song()`, `timeMap()` accessors; `src/gui/expression_lane.{h,cpp}` `ExpressionLaneWidget` (active track; `setLane`
refuses reserved controllers; draw line on grid steps of the roll's snap division (one beat when snapping is off);
Alt-drag erase; Escape cancels; `[`/`]` cycle lanes; articulation lane with text markers and keys 1-6 -> one
ArticulationSet edit through `LayeredRollWidget::submitEdit`).

## Technical Context

C++20 MSVC /W4 /WX; Qt 6 Widgets. Tests: `core.pianoroll_expression` (policy over all 128 numbers against the export
policy; drawLine examples; validation codes; apply oracle; randomized >= 2,000 edits with canonical order, other lanes
and program changes untouched, written-and-reread full-song SMF equal to the song's controller events per track in
order and controllers before note-ons at equal ticks, production export ok; articulation edits with keyswitch and
controller maps against an independent count; undo exact) and `test_expression_lane` (widget through the document).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| Transactional edits / locks | Pass: one validated edit via the sink; lock re-checked at apply |
| Offline; no schema/export format change | Pass |
| VI Honest claims | Pass |

## Project Structure

```text
include/midigenesis/pianoroll/{expression,edit}.h, src/pianoroll/{expression,edit}.cpp
src/gui/expression_lane.{h,cpp}, src/gui/pianoroll_edit.{h,cpp}, src/gui/pianoroll_raster.{h,cpp}
tests/core_standalone/pianoroll_expression_check.cpp, tests/pianoroll.cmake, tests/gui/test_expression_lane.cpp
docs/round3/research/expression-lanes.md; sources S616, S617
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
