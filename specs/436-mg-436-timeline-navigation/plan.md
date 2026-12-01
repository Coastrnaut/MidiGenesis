# Implementation Plan: MG-436 Timeline navigation

**Branch**: `worktree-agent-ad5b164d6783183bb` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/timeline/navigation.h` / `src/timeline/navigation.cpp`: `fitZoom`, `fitRange`,
`fitSong`, `fitSection`, `zoomStep` (factor 2, anchored with MG-408 `Viewport::zoomedAt`), `scrollExtent` /
`clampToSong`, `Overview` (strip zoom fitting the song, window rectangle) with `overviewJump`, `SharedPlayhead`
(tick, follow, serial, listeners), `followPlayhead` (page to 10%), `playheadX`. The draw list gains the overview
strip (layout.minimapHeight > 0) and the playhead line. The Qt view fits the song on first build, offers +/-, F,
Shift+F, Home/End, PageUp/PageDown, wheel and Ctrl+wheel, a synchronized horizontal `QScrollBar` (S514), strip clicks,
and subscribes to a `SharedPlayhead` with per-view follow suspension on manual scroll.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the view.

**Primary Dependencies**: MG-408 Viewport (integer mapping, bounds, zoomedAt), MG-432..435 timeline modules.

**Storage**: none.

**Testing**: `core.timeline_navigation` (160-bar and 100k-note large fixture: fit at widths 200..16,384, anchored zoom
40 steps each way, scroll clamps, overview exactness and jumps, shared playhead with two viewports, follow paging,
draw-list command bounds; times printed) and `test_timeline_view` additions (keys, wheel, scroll bar sync, strip
click, shared playhead between two views, follow suspension).

**Target Platform**: Windows x64. **Project Type**: core extension + Qt widget.

**Performance Goals**: navigation operations O(1) plus O(meters) bar lookups; draw list O(visible items + columns).

**Constraints**: all arithmetic within MG-408 bounds; no song mutation; no MainWindow change (see spec Assumptions).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| IV Exactness | Pass: integer rational zoom, anchored zoom proven per step. |
| V Test-first | Pass: red-phase log. |
| VI Honest quality | Pass: timings recorded as measurements only, no performance claim. |
| Accessibility | Pass: every navigation action has a key; reduced motion: paging, no animation. |

Post-design re-check: pass.

## Project Structure

```text
specs/436-mg-436-timeline-navigation/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/navigation-contract.md
include/midigenesis/timeline/navigation.h, include/midigenesis/timeline/render.h (overview, playhead)
src/timeline/navigation.cpp, src/timeline/render.cpp
src/gui/timeline_view.{h,cpp}
tests/core_standalone/timeline_navigation_check.cpp, tests/timeline.cmake, tests/gui/test_timeline_view.cpp
docs/round3/research/timeline-navigation.md
```

## Thread and transaction boundaries

UI thread; playhead listeners synchronous. No persistence.

## Complexity Tracking

No violations.
