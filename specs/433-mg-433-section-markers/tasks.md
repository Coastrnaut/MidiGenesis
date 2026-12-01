# Tasks: MG-433 Section markers

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/markers-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/section-markers.md (S510, S513 already registered with MG-433 in docs/research/sources.json); run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.timeline_markers` (PASS_REGULAR_EXPRESSION `timeline_markers_check: OK`) in tests/timeline.cmake; tests/gui/test_timeline_view.cpp is picked up by the existing tests/gui glob

## Phase 2: Foundational

- [X] T003 Declare markers.h and render.h per contracts/markers-contract.md in include/midigenesis/timeline/
- [X] T004 Write tests/core_standalone/timeline_markers_check.cpp: kind table (every word in data-model "Kind table", upper/mixed case, >= 5 unknown types incl. empty -> custom); exactMicros vs a tick-by-tick oracle (per tick add microsPerQuarter at that tick to a numerator, compare floor(numerator / ppq)) on fixtures with tempo changes inside and at section boundaries and >= 200 randomized songs (variable meters, tempos); "tempo change at begin belongs to this section, at end to the next"; markers' begin/end equal MG-432 entries; description text format; time_overflow and tick_range refusals; every-pixel hit oracle over >= 6 viewport zoom/scroll states using brute force on markerRect (later-starting wins, minimum width 1, gaps and outside -> none); adjacentMarker order; draw list digest stable and marker rect commands equal markerRect + headerWidth; song byte-identical
- [X] T005 [P] Write tests/gui/test_timeline_view.cpp (offscreen): view's currentDrawList equals buildTimelineDrawList for the same inputs; a mouse click inside a marker emits sectionActivated with that section's exact begin/end; a click in a gap emits nothing; Right/Left keys move between markers and emit; accessibleName/statusText set; document change rebuilds the model (stale model never shown)
- [X] T006 Stub src/timeline/markers.cpp, src/timeline/render.cpp, src/gui/timeline_view.cpp and record the failing run in .autonomy/evidence/MG-433/red-phase.log

## Phase 3: User Story 1 - read form from markers (P1)

- [X] T007 [US1] Implement sectionKindOf/sectionKindName, exactMicros (checked 64-bit; errors timeline.tick_range, timeline.time_overflow), formatMicros ("m:ss.mmm", floor ms), buildMarkers (meter/tempo at start, changes strictly inside, description "<Kind> '<label>' (<type>), bars a-b (n bar[s]), starts m:ss.mmm, lasts m:ss.mmm[, locked]") in src/timeline/markers.cpp

## Phase 4: User Story 2 - click selects region (P1)

- [X] T008 [US2] Implement markerRect (x0 = xOfTick(begin), x1 = max(x0 + 1, xOfTick(end))), markerDrawOrder (ascending (begin, index)), markerAt (largest (begin, index) among hits), adjacentMarker (time order; no current -> first/last) in src/timeline/markers.cpp
- [X] T009 [US2] Implement TimelineLayout::canvasViewport, timelineTheme (MG-410 theme tokens) and buildTimelineDrawList (background, header column, marker row rects in draw order, locked Dashed / focused Thick outline, labels in markers >= 24 px; the text "No sections" in the marker row when there are none) in src/timeline/render.cpp
- [X] T010 [US2] Implement mg::gui::ArrangementTimelineView in src/gui/timeline_view.{h,cpp}: rebuild Timeline + markers on StudioDocument::changed, paint with paintDrawList, mouse press -> markerAt -> sectionActivated, Left/Right -> adjacentMarker, accessible name "Arrangement timeline", accessible description = focused marker description or "No sections"; tooltip over a marker = its description (covers sub-pixel markers); no song mutation

## Phase 5: Polish

- [X] T011 Release build -j 16; ctest -R "core\.timeline_|test_timeline_view" -j 16; core-only build + ctest; save .autonomy/evidence/MG-433/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish; T005 parallel with T004.

## Implementation Strategy

MVP = US1 (exact markers); US2 adds geometry, draw list and the Qt view.

## Phase 6: Convergence

- [X] T012 Re-derive the focused marker by section key after each rebuild in src/gui/timeline_view.cpp (clear it when the key is gone) and cover it in tests/gui/test_timeline_view.cpp, per spec Edge Cases: song change while a marker is selected (partial)
