# Tasks: Compare two songs by beats or by time

**Input**: design documents in `specs/1386-mg-1386-a-b-player-musician-measure-part-2/`
**Tests**: requested (constitution V), written with the code; their run is deferred to the final test run.

## Phase 1: Setup

- [x] T001 Add `include/midigenesis/timeline/time_axis.h` with the places in time of `data-model.md` (960 per second, floor of the exact time)

## Phase 2: Foundational

- [x] T002 Places in both directions and the time copies of the read model and the notes in `src/timeline/time_axis.cpp` and `src/timeline/hierarchy.cpp` (FR-003, FR-008)

## Phase 3: User Story 1 - Switch the axis (P1)

**Goal**: both songs on the chosen axis. **Independent test**: `beatAndTimeViews`.

- [x] T003 [US1] Draw, fit, zoom and scroll on the time copy in `src/gui/timeline_view.cpp` when the axis is time (FR-002, FR-003, FR-007)
- [x] T004 [US1] Add the "Axis" list to `src/gui/timeline_compare_panel.cpp`, apply it to both views and the marks, and name it in the text (FR-001, FR-002, FR-006)

## Phase 4: User Story 2 - Keep working (P2)

**Goal**: the same musical results on both axes. **Independent test**: choose a bar in the time view.

- [x] T005 [US2] Translate chosen places, the chosen range and the play position in `src/gui/timeline_view.cpp` (FR-005)
- [x] T006 [US2] Keep both views at the same place in the time view in `src/gui/timeline_compare_panel.cpp` (FR-004)

## Phase 5: Checks

- [x] T007 Write `beatAndTimeViews` in `tests/gui/test_timeline_compare_panel.cpp`: places of a bar, of a second, tempo change, switch back, chosen bar
- [x] T008 Register `gui.timeline_compare.beat_and_time_views` in `tests/qt/CMakeLists.txt`, add its row to `tests/test-audit.tsv` and the new control to `docs/lab/engineering/rounds/round3/ux/capability-map.md`
- [x] T009 Compile the touched targets in Release without a warning
- [x] T010 Run the new test, the panel's and the timeline view's tests (SC-001..SC-003); run deferred to the final test run (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001, T002, T003, T004, then T005 and T006; T007..T010 last.

## Implementation strategy

T001..T004 give the switch; T005 and T006 make the time view fully usable.

## Phase 6: Convergence

- [x] T011 Show the same bars again after time and back to beats when the musician had zoomed or scrolled before, in `src/gui/timeline_compare_panel.cpp`, with a zoom before the switch in `beatAndTimeViews` per SC-002 (contradicts)

## Phase 7: Convergence (a test for each half)

- [x] T012 Slot marksAndChoicesOnBothAxes in tests/gui/test_timeline_compare_panel.cpp: the mark of a changed bar stands at its bar on both axes, two tempo changes, section and track chosen on both axes, scrolling in the time view, ticks unchanged on the beat axis, and the axis stays with other versions, per FR-002, FR-003, FR-004, FR-005 and FR-007 (partial) (written, not run)
