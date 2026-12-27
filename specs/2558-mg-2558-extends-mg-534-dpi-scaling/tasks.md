# Tasks: MG-2558 Extends MG-534 DPI scaling

**Input**: specs/2558-mg-2558-extends-mg-534-dpi-scaling/ (plan, spec, research, data-model, contracts, quickstart)
**Tests**: requested by the ledger (backlog.r8_285.ac01..ac03 with planted variants).

## Phase 1: Setup

- [X] T001 Create tests/gui/test_dpi_scaling_ext.cpp with MG-534's main (font folder for the offscreen platform), the scale check (device pixel ratio equals QT_SCALE_FACTOR) at the start of every slot, the studio2 window options and the dense song (16 tracks "Track NN with a long descriptive name for scaling", 64 notes each, half in adjacent 1/16 runs)

## Phase 2: User Story 1 - dense song on the piano roll screen (P1)

- [X] T002 [US1] Slot denseRollScreen: Studio 2.0 window 1280 x 800, dense song, Workspace::Edit, every shown dock of the page raised in turn, `clipFindings` + `clipScannedCount` at font x1 and x1.5; 0 findings, > 20 judged, the layered roll shows 16 tracks
- [X] T003 [US1] Slot denseRollScreenPlanted: a push button planted on the Edit page at 20 x 10 is reported; MG-534's passed scan (legacy window, three-track song, default layout) reports 0 findings
- [X] T004 [US1] Fix any clipped control the dense scan reports (presentation only, under src/gui/), named here when found. Result: none found (0 clipped at every scale and font)

## Phase 3: User Story 2 - names at every scale (P1)

- [X] T005 [US2] Slot namesAtScale: every workspace page, `namingDefects(&w)` plus shown docks, plus the `name.elided` rule (a spoken name ending in "…" or "..." whose prefix starts a longer caption or tooltip of the control); 0 defects
- [X] T006 [US2] Slot namesAtScalePlanted: a button whose accessible name is its elided caption is reported by `name.elided`; `namingDefects` on it reports nothing
- [X] T007 [US2] Fix any elided or missing name found (src/gui/), named here when found. Result: none found (0 defects on 5 pages at every scale)

## Phase 4: User Story 3 - boundary tie rule (P2)

- [X] T008 [US3] Change PianoRollWidget::hit in src/gui/editors.cpp to the half-open rule (left <= x < right, the later note at a shared boundary) and write the tie rule in src/gui/editors.h and in the LayeredRollWidget class comment in src/gui/pianoroll_raster.h
- [X] T009 [US3] Slot boundaryClick: notes A [960, 1080) and B [1080, 1200) at one pitch; on LayeredRollWidget (gesture().selectedIds()) and PianoRollWidget (selected()), press/release events at logical x = (d + 0.5) / scale for the 3 device pixels before and after the boundary; expected note by the tie rule; 12 of 12
- [X] T010 [US3] Slot boundaryClickPlanted: the inclusive rule (QRectF::contains, first note wins) as a test function gives A at the boundary pixel and fails the oracle, while MG-534's centre clicks select A and B correctly under it

## Phase 5: Polish

- [X] T011 Register backlog.r8_285.ac01/ac02 (+ _125, _150, _200 with QT_SCALE_FACTOR), ac03 and ac03_planted (1.25), ac01_planted and ac02_planted (1) in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 600); the glob's test_dpi_scaling_ext at QT_SCALE_FACTOR 1.25 with TIMEOUT 900
- [X] T012 Build mg_studio_tests through the token; run `^backlog\.r8_285\.`, test_dpi_scaling*, test_layered_roll_*, governance interface_index and r6_test_honesty; name any golden changed

## Dependencies

T001 -> US1, US2, US3 (same file, sequential) -> T011 -> T012. T008 before T009.

## Implementation strategy

MVP: US3 (the tie rule fix). Then US1, US2.
