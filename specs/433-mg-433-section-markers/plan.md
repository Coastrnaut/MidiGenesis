# Implementation Plan: MG-433 Section markers

**Branch**: `worktree-agent-ad5b164d6783183bb` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/timeline/markers.h` / `src/timeline/markers.cpp`: kind mapping, exact microsecond time
(`exactMicros`), `buildMarkers(const Timeline&)`, pixel rectangles and hit testing on the shared MG-408 integer
viewport, previous/next navigation, description text. Qt-free `include/midigenesis/timeline/render.h` /
`src/timeline/render.cpp`: a timeline layout and a backend-neutral `roll::DrawList` for the marker row (extended by
MG-434..436), so the existing MG-407 `paintDrawList` executes it and the `RecordingBackend` is the oracle. New Qt view
`src/gui/timeline_view.{h,cpp}` (`mg::gui::ArrangementTimelineView`): rebuilds the read model on document change,
paints the draw list, maps clicks and keys to marker hits and emits `sectionActivated(index, begin, end)`. Not added
to the main window in this feature (MG-436 adds an optional hidden dock).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the view only.

**Primary Dependencies**: mg_core (`TimeMap`, MG-432 `Timeline`, MG-408 `roll::Viewport`, MG-407 `roll::DrawList`,
MG-410 `TrackPalette` theme tokens); mg_gui (`StudioDocument`, MG-407 `paintDrawList`, read-only use).

**Storage**: none.

**Testing**: `core.timeline_markers` (Qt-free; tick-by-tick oracle for microseconds, every-pixel hit oracle, kind
table, draw list via RecordingBackend), `test_timeline_view` (QtTest, offscreen: widget draw list equals the Qt-free
list, click and keyboard emit the right section region, accessible names).

**Target Platform**: Windows x64.

**Project Type**: core library extension + Qt widget.

**Performance Goals**: markers O(sections x (tempo + meter changes)); hit test O(markers) per click.

**Constraints**: no song mutation; integer-only tick and time arithmetic; no edits to MG-411..415 files
(`src/gui/pianoroll*`, `src/pianoroll`): the view only includes `pianoroll_raster.h`.

**Scale/Scope**: sections per song are tens to hundreds.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free deterministic core | Pass: markers and draw list in mg_core; Qt only in src/gui. |
| IV Verified MIDI correctness | Pass: exact integer time against an independent oracle. |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest quality | Pass: view test is an automated offscreen check, not a usability claim. |
| Studio 2.0 accessibility | Pass: text description per marker, keyboard previous/next, accessible names; kind shown as text, not colour. |
| Single authority | Pass: markers are derived from the MG-432 read model; the view never edits the song. |

Post-design re-check: pass.

## Project Structure

```text
specs/433-mg-433-section-markers/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/markers-contract.md
include/midigenesis/timeline/markers.h, include/midigenesis/timeline/render.h
src/timeline/markers.cpp, src/timeline/render.cpp
src/gui/timeline_view.h, src/gui/timeline_view.cpp
tests/core_standalone/timeline_markers_check.cpp, tests/timeline.cmake
tests/gui/test_timeline_view.cpp
docs/round3/research/section-markers.md
```

## Thread and transaction boundaries

All model work runs on the UI thread on document change (sections are few); no transaction, no persistence. The
view emits signals only; MG-435 connects them to the shared selection model.

## Complexity Tracking

No violations.
