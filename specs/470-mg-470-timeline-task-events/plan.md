# Implementation Plan: MG-470 Timeline task events

**Branch**: `worktree-agent-a0a1c2bec0e2554d8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Stored task activity and proposal markers on the arrangement's bar axis, from the MG-468 cards (which already carry
each task's region scope, tracks and every stored candidate). Pure geometry shared by drawing and hit testing; the
region a click selects comes from the MG-435 `tl::selectBars` over the song and the arrangement timeline model.

Core (Qt-free, module `orchestration`):
- `include/midigenesis/orchestration/task_timeline_events.h`, `src/orchestration/task_timeline_events.cpp`:
  `TaskEventKind`, `TaskTimelineEvent{label}`, `TaskTimeline{laneRoles, events, cards, songBars, details, text}`,
  `buildTaskTimeline(cards, songBars)` (one lane per role in first-task order; task events in queue order, then one
  proposal marker per stored candidate at its task region's start bar), `taskTimelineFor(service, session)`
  (head snapshot -> `tl::Timeline::build` -> `roleTaskCardsFor`), `taskEventRects(t, timeline, canvasVp, xOffset)`
  (x = header + canvasVp.xOfTick(barToTick(from-1)); task width to barToTick(to); markers fixed 24 px),
  `hitTaskEvent(rects, x, y)` (last containing rect: markers on top), `taskEventScope(e, timeline, song)` (exact
  bars; scope tracks by name; none in the song -> `orch.timeline.tracks`; out of range -> the range error, never clipped).

Qt (mg_gui): `src/gui/task_event_strip.{h,cpp}`: `TaskEventStrip(doc, ArrangementTimelineView*, tl::SharedSelection*)`
follows the view's viewport (`viewportChanged`) and layout header; paints lanes, bars (state symbol + word, token
colour) and markers (diamond + "P"); click / Enter / Space activates (sets `SharedSelection::setRange`, details text,
signal `eventActivated(taskId, kind)`); Left/Right move focus; accessible description = focused label + listing.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets in the GUI only.
**Primary Dependencies**: MG-468 cards, MG-432/433/435 timeline model, layout, range selection, MG-434 shared selection.
**Storage**: none; read-only.
**Testing**: `core.agentviz_timeline_events` (every-pixel hit oracle over the drawn rects; exact scope per event;
unknown track refused; zero writes); `test_task_event_strip` (SQLite workspace + ArrangementTimelineView: click on a
bar and a marker sets the shared selection to the stored region; keyboard; details).
**Constraints**: zero writes/network; markers >= 24 px.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| VI Honest claims | Pass (stored regions and states only) |
| VII Privacy | Pass |
| Studio 2.0 durable workspace | Pass (selection is view state; no song change) |

## Project Structure

```text
include/midigenesis/orchestration/task_timeline_events.h, src/orchestration/task_timeline_events.cpp
src/gui/task_event_strip.{h,cpp}
tests/core_standalone/agentviz_timeline_events_check.cpp, tests/gui/test_task_event_strip.cpp, tests/agentviz.cmake
docs/round3/research/mg-470-timeline-task-events.md; source S844 (reused S510)
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
