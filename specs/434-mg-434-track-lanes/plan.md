# Implementation Plan: MG-434 Track lanes

**Branch**: `worktree-agent-ad5b164d6783183bb` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/timeline/lanes.h` (`laneStyle` = MG-410 `trackStyle` with the track's layer entry,
`columnSpan`, `densityStrip` over the MG-407 scene's interval index, `laneCues`, `laneAt`, `laneRect`/`clipRect`)
and `include/midigenesis/timeline/selection.h` (`SharedSelection` view-state model with listeners and serial;
`syncActiveLayer` applying the active track to the MG-409 `TrackLayerModel`; `reconcile` dropping removed tracks).
`buildTimelineDrawList` gains lanes: header name + badges, clip blocks in the lane style (Ghost layer), density bars
(Overlay layer), active-lane outline (Selection layer), "No tracks". The Qt view takes an optional `SharedSelection*`
and `TrackLayerModel*`, builds a `roll::Scene` with the timeline on each document change, selects lanes by click and
Up/Down, and repaints on selection notifications.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the view only.

**Primary Dependencies**: MG-432 `Timeline`, MG-433 render/markers, MG-407 `roll::Scene`/`TrackItems::query`, MG-408
`Viewport`, MG-409 `TrackLayerModel`, MG-410 `TrackPalette`/`trackStyle`/`makeRenderTheme`.

**Storage**: none (selection is view state, never persisted).

**Testing**: `core.timeline_lanes` (Qt-free: colour equality vs `makeRenderTheme` and roll note style for SC-001,
density oracle, cue truth table, 500-operation selection/sync property test, draw-list lane geometry, song
byte-identical) and `test_timeline_view` additions (lane click/keys drive the shared selection and layer model;
external selection highlights the lane).

**Target Platform**: Windows x64. **Project Type**: core library extension + Qt widget.

**Performance Goals**: density per lane O(visible notes x their pixel width + columns) via the interval index.

**Constraints**: no song mutation; no edits to MG-411..415 files; MG-433 marker draw contract unchanged (markers stay
the only Active-layer rectangles).

**Scale/Scope**: tracks per song tens to hundreds; lanes below the visible height are skipped in the draw list.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: lanes and selection in mg_core. |
| V Test-first | Pass: red-phase log. |
| VI Honest quality | Pass: automated checks only; no usability claim. |
| Studio 2.0 shared selection / no duplicated score | Pass: one SharedSelection; lanes derived; no song writes. |
| Accessibility (non-colour cues) | Pass: M/S/L text badges, descriptions, keyboard lane selection. |

Post-design re-check: pass.

## Project Structure

```text
specs/434-mg-434-track-lanes/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/lanes-contract.md
include/midigenesis/timeline/lanes.h, include/midigenesis/timeline/selection.h, include/midigenesis/timeline/render.h (extended)
src/timeline/lanes.cpp, src/timeline/selection.cpp, src/timeline/render.cpp (extended)
src/gui/timeline_view.{h,cpp} (extended)
tests/core_standalone/timeline_lanes_check.cpp, tests/timeline.cmake, tests/gui/test_timeline_view.cpp
docs/round3/research/track-lanes.md
```

## Thread and transaction boundaries

UI thread only; selection listeners run synchronously on the caller's thread. No transactions or persistence.

## Complexity Tracking

No violations.
