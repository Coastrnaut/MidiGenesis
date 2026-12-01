# Implementation Plan: MG-445 Timeline comparison

**Branch**: `445-mg-445-timeline-comparison` (worktree branch `worktree-agent-a3139ac6dc0c37cfe`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/arrange/timeline_compare.h` / `src/arrange/timeline_compare.cpp`: `compareTimelines`
(pure; stable-id diff per track, cells over the after version's section spans, section/chord/key/tempo/metre
changes, text), `readVersion` (branch head via `snapshot`, "rev_" id via `snapshotAt`; read only) and
`compareVersions`. Qt: `ArrangementTimelineView` gains a `viewportChanged()` signal (emitted when the person scrolls
or zooms) and `setViewport` keeps the scroll bar and accessible text in sync; the undocked `TimelineComparisonPanel`
holds two private read-only `StudioDocument` copies (never attached, never the studio document), two timeline views
(side by side) or the after view plus a `ComparisonStrip` (overlay), synchronizes viewports both ways with a
re-entrancy guard, and lists differences as text.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-432..436 timeline view and navigation, MG-322 read APIs, MG-442 alternative branches (as
natural comparison targets).

**Testing**: `core.timeline_compare` (Qt-free): hand-computed differences (moved section, 3 changed notes, added and
removed notes, added/removed track, chord/key/tempo/metre flags), identical versions, different lengths; workspace:
`compareVersions(main, alternative)` and a revision id; unknown refs refused; branch heads, version count and latest
checkpoint unchanged. `test_timeline_compare_panel` (Qt, SQLite workspace): labels, synchronized scroll/zoom both
directions via keys and scroll bar, overlay strip and mode toggle, difference text, heads/history/open song/undo depth
unchanged, names.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| IV Exactness | Pass: tick-identical viewports; id-based diff. |
| V Test-first | Pass. |
| VII Provenance | Pass: S623 registered. |
| Studio 2.0 (no competing mutable score; read models stay read models) | Pass: private read-only copies, read snapshots. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/arrange/timeline_compare.h, src/arrange/timeline_compare.cpp
src/gui/timeline_view.{h,cpp} (viewportChanged signal; setViewport syncs scroll bar)
src/gui/timeline_compare_panel.{h,cpp}
tests/core_standalone/timeline_compare_check.cpp, tests/arrangement.cmake, tests/gui/test_timeline_compare_panel.cpp
docs/round3/research/mg-445-timeline-comparison.md, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

UI thread; read snapshots only; no persistence.

## Complexity Tracking

No violations.
