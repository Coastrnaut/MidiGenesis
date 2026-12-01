# Tasks: MG-408 Viewport coordinates

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/viewport-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register S425 and S428 (and MG-408 uses of S420, S424) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/viewport-coordinates.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.pianoroll_viewport` (PASS_REGULAR_EXPRESSION `pianoroll_viewport_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare in include/midigenesis/pianoroll/viewport.h: `kMaxTick = 2^40`, `kMaxViewportExtent = 16384`, `kMaxRowHeight = 256`, `kMaxZoomNum = 65536`, `kMaxZoomDen = 2^24`, `Zoom::validate`, `Viewport::validate`, `clampScroll`, `pixelSpan`, `tickAtX`, `zoomedAt`; create include/midigenesis/pianoroll/grid.h (GridKind, GridLine, GridLines, gridLines)
- [X] T004 Write tests/core_standalone/pianoroll_viewport_check.cpp: independent quotient/remainder oracle; round trips over >= 40 zooms x 20 scrolls x 2,000 ticks incl. near 0 and near 2^40; vertical rows; 1,000 anchored zoom trials and overview->detail->overview restoration; variable meter grid (4/4, 3/4, 7/8, 5/4, 6/8) at 10 zooms; thinning/omission flags and count bound; negative validation suite (each error code); saturation; scene rejects notes with start < 0 or end > 2^40
- [X] T005 Stub the new functions and record the failing run in .autonomy/evidence/MG-408/red-phase.log

## Phase 3: User Story 1 - exact mapping (P1)

- [X] T006 [US1] Implement saturation in `absX`, `pixelSpan`, `tickAtX`, defensive x clamp in `firstTickAtX` in src/pianoroll/viewport.cpp

## Phase 4: User Story 2 - anchored zoom (P1)

- [X] T007 [US2] Implement `zoomedAt` (anchor tick = firstTickAtX(anchor); scrollX' = absX'(t) - anchor) in src/pianoroll/viewport.cpp

## Phase 5: User Story 3 - variable-meter grid (P1)

- [X] T008 [US3] Implement `gridLines` in src/pianoroll/grid.cpp (exact bar starts, jump past bars narrower than 2 px via tickToBar(firstTickAtX(lastX + 2)), beats >= 6 px, iteration bound 2 x width + 8, outOfRange when the bar index could exceed INT_MAX)
- [X] T009 [US3] Replace the MG-407 grid loop in src/pianoroll/drawlist.cpp with `gridLines`

## Phase 6: User Story 4 - long songs and bounds (P2)

- [X] T010 [US4] Implement `Zoom::validate`, `Viewport::validate` (errors pianoroll.viewport_size, pianoroll.row_height, pianoroll.zoom_out_of_range, pianoroll.scroll_out_of_range) and `clampScroll` in src/pianoroll/viewport.cpp
- [X] T011 [US4] Reject notes with start < 0 or end > kMaxTick in src/pianoroll/scene.cpp

## Phase 7: Polish

- [X] T012 Release build -j 16; ctest -R "core.pianoroll_(viewport|scene)|test_layered_roll_raster"; core-only build and ctest; save .autonomy/evidence/MG-408/verification.log (Debug not built by the agent per owner speed rules)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish. T001 can run in parallel with T002-T004.

## Implementation Strategy

MVP = US1 (exact mapping); US2-US4 complete the acceptance in the same commit set. Data-model constraints quoted in T003/T010: width and height "0..16,384", rowHeight "1..256", zoom "1 <= num <= 65,536; 1 <= den <= 16,777,216", scrollX "[-16,384, absX(2^40)]", scrollY "[-16,384, 128 x rowHeight]".

## Phase 8: Convergence

- [X] T013 Base the bar-index overflow guard in src/pianoroll/grid.cpp on the song's shortest actual bar (min ticksPerBar over TimeMap::meters()) and test that a 4/4 song near 2^40 still gets exact bar lines in tests/core_standalone/pianoroll_viewport_check.cpp per FR-006 (partial)
