# Tasks: MG-418 Zoom and pan

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/navigation-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S564 (Ableton 10.2 Zooming and Navigating) and S565 (Qt QWheelEvent) for MG-418 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/zoom-and-pan.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_navigation` in tests/pianoroll.cmake and the scale-factor variants of `test_layered_roll_navigation` (QT_SCALE_FACTOR 1.25, 1.5, 2) in tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare the navigation contract (ladders "e = -20..4, 2^e then 1.5 x 2^e"; rows "2..64"; zoomHorizontal, zoomVertical, panBy, wheelAction, WheelNavigator, fitTicks, fitPitches, noteBounds, songBounds, fitBounds, logicalPixel, zoomDescription) in include/midigenesis/pianoroll/navigation.h with stubs in src/pianoroll/navigation.cpp
- [X] T004 Write tests/core_standalone/pianoroll_navigation_check.cpp and record the failing run in .autonomy/evidence/MG-418/red-phase.log

## Phase 3: User Story 1 - anchored zoom (P1)

- [X] T005 [US1] Tests: ladder exact, ascending, within MG-408 bounds; 20,000 random anchored zooms (both axes) keep the anchor tick in the anchor pixel span and the anchor pitch row; limits change nothing; wheel accumulation 8 x 15 == 1 x 120 for each action
- [X] T006 [US1] Implement ladders, nearest index, zoomHorizontal/zoomVertical and WheelNavigator in src/pianoroll/navigation.cpp

## Phase 4: User Story 2 - predictable pan (P1)

- [X] T007 [US2] Tests: 10,000 random pan round trips exact; clamping; scroll amounts per notch (3 rows, 48 px); implement panBy and the scroll actions

## Phase 5: User Story 3 - display scales (P1)

- [X] T008 [US3] Core: logicalPixel floor and simulated physical positions at scales 1, 1.25, 1.5, 2 keep the anchored-zoom invariant; widget: floor all mouse/wheel positions (src/gui/pianoroll_raster.cpp)

## Phase 6: User Story 4 - fit and keys (P2)

- [X] T009 [US4] Tests and implementation: fitTicks/fitPitches/fitBounds optimality (all target notes visible with margin, next ladder level does not fit), empty bounds unchanged, noteBounds/songBounds
- [X] T010 [US4] Widget: wheelEvent via WheelNavigator, keys Ctrl+=/-, Ctrl+Shift+=/-, Page Up/Down, Ctrl+Page Up/Down, Z, X, slots fitSelection/fitSong, status "Nothing to fit.", zoom text in the accessible description, in src/gui/pianoroll_raster.h/.cpp
- [X] T011 [US4] Add tests/gui/test_layered_roll_navigation.cpp (real QWheelEvents with modifiers, anchor invariants, keys, fit selection/song, piano keyboard follows, song unchanged), run at each registered scale factor

## Phase 7: Polish

- [X] T012 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll|timeline" -j 16; core-only build and ctest; save .autonomy/evidence/MG-418/verification.log

Optional real validation (not part of this feature's evidence): owner check on a physical 150%/200% display and a high-resolution wheel or touchpad.

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish. T001/T002 parallel.

## Phase 8: Convergence

- [X] T013 Test in tests/gui/test_layered_roll_navigation.cpp that X and Z on an empty song change nothing and set the status "Nothing to fit." per spec Error states / Edge Cases (partial)
- [X] T014 Test in tests/gui/test_layered_roll_navigation.cpp that a Ctrl+wheel zoom during a note drag commits nothing by itself and the drag still produces exactly one edit on release per Clarifications "held mouse button during wheel zoom" (partial)
- [X] T015 Expose the status text check: assert the keyboard zoom anchors at the pointer when it is over the roll (QCursor inside) per FR-005 (partial)
