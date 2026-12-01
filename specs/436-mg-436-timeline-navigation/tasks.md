# Tasks: MG-436 Timeline navigation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/navigation-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/timeline-navigation.md (S510, S511, S512, S514 registered for MG-436); run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.timeline_navigation` (`timeline_navigation_check: OK`) in tests/timeline.cmake

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/timeline/navigation.h per contracts/navigation-contract.md; add `std::optional<Tick> playhead` to TimelineFrame in include/midigenesis/timeline/render.h
- [X] T004 Write tests/core_standalone/timeline_navigation_check.cpp with a deterministic 160-bar song (3/4, 4/4, 7/8 regions, 20 tracks, 100,000 notes) and a 160-bar 4/4 song: fitSong at widths {200, 333, 800, 1920, 4096, 16384} puts bar 0 at the left margin and the end of bar 160 inside the canvas ("usable W = width - 2 x kNavMargin"); fitSection/fitRange show exactly the target; zoomStep 40 steps in and 40 out from several anchors keeps the anchor tick in the anchor pixel and never leaves "num <= 65,536, den <= 2^24" (atLimit reported); scroll clamps at both ends; overview window equals the visible range (x, w >= 2) for many states and overviewJump centres exactly; SharedPlayhead notifies once per change and two viewports at different zooms give playheadX = their own xOfTick; followPlayhead pages to width/10 only when outside; draw list for the large fixture at fit and at deep zoom has density bars <= one per column per lane and a strip + playhead line; times printed; song byte-identical
- [X] T005 [P] Extend tests/gui/test_timeline_view.cpp: the view opens fitted to the song; +/- zoom, F, Shift+F (selection or focused section), Home/End, PageUp/PageDown; Ctrl+wheel zoom and wheel scroll; scroll bar value mirrors scrollX and moving it scrolls; strip click centres; two views share one SharedPlayhead (both draw the line at their own x); manual scroll suspends follow, F resumes it; song unchanged
- [X] T006 Stub src/timeline/navigation.cpp and record the failing run in .autonomy/evidence/MG-436/red-phase.log

## Phase 3: User Story 1 - overview first, zoom, fit, scroll (P1)

- [X] T007 [US1] Implement navEnd, fitZoom, fitRange, fitSong, fitSection, zoomStep, scrollExtent, clampToSong, scrollBy in src/timeline/navigation.cpp

## Phase 4: User Story 2 - overview strip (P1)

- [X] T008 [US2] Implement overview/overviewJump in src/timeline/navigation.cpp and draw the strip (layout.minimapHeight > 0: header-coloured band, section blocks in Grid layer, window outline Thick in Selection layer) in src/timeline/render.cpp

## Phase 5: User Story 3 - shared playhead (P1)

- [X] T009 [US3] Implement SharedPlayhead, playheadX, followPlayhead in src/timeline/navigation.cpp; draw the playhead line (Overlay layer, 1 px, marker row to the last lane) in src/timeline/render.cpp
- [X] T010 [US3] Extend ArrangementTimelineView (src/gui/timeline_view.{h,cpp}): minimapHeight 14, fit song on first non-empty build and while not user-zoomed, keys/wheel per FR-008, QScrollBar child "timelineScrollBar" synchronized both ways, strip click -> overviewJump, setPlayhead (subscribe; follow pages unless suspended; manual scroll suspends; F/Shift+F resume)

## Phase 6: Polish

- [X] T011 Release build -j 16; ctest -R "core\.timeline_|test_timeline_view" -j 16; core-only build + ctest; save .autonomy/evidence/MG-436/verification.log with the printed large-fixture timings (measurements only)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish; T005 parallel with T004.

## Implementation Strategy

MVP = US1 (fit/zoom/scroll exact on long songs); US2 adds the strip; US3 the shared playhead.

## Phase 7: Convergence

- [X] T012 Clear a view's follow suspension when the shared follow preference is re-enabled (off then on) in src/gui/timeline_view.cpp, with a view test, per FR-006 (partial)
- [X] T013 Report in the view's status text when fit song cannot fit the whole song at the smallest zoom (FitResult::fits false) in src/gui/timeline_view.cpp, per spec Edge Cases (partial)
