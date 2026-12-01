# Tasks: MG-417 Grid and snap

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/snap-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S562 (Ableton 6.10 editing grid, 10.2.1, 10.5.5, 10.5.11) and S563 (Fender Studio Pro "The Grid") for MG-417 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/grid-and-snap.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_snap` (PASS `pianoroll_snap_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare GridDivision ("denominator in {1,2,4,8,16,32,64}; tupletActual, tupletNormal in 1..15, both 1 or both > 1; dotted not with a tuplet"), TickStep, gridStep, gridPosition, gridFloor, gridNext, snapTick, SnapSettings/snapActive, DivisionLines/divisionLines, QuantizeOptions ("strengthPercent 1..100"), QuantizeChange, QuantizePreview, quantizePreview, quantizeEdit in include/midigenesis/pianoroll/snap.h with stubs in src/pianoroll/snap.cpp; add EditKind::Timing + NoteTiming + NoteEdit::timings to include/midigenesis/pianoroll/edit.h; add RollGesture::setSnap/setSnapOverride/nudgeGrid to include/midigenesis/pianoroll/gesture.h (stubs)
- [X] T004 Write tests/core_standalone/pianoroll_snap_check.cpp (test-local exact oracle over 8 bars of 4/4, 7/8, 3/4, 5/16, 6/8, 4/4 for 18 divisions) and record the failing run in .autonomy/evidence/MG-417/red-phase.log

## Phase 3: User Story 1 - exact positions (P1)

- [X] T005 [US1] Implement gridStep/gridPosition/gridFloor/gridNext/snapTick/validate/label in src/pianoroll/snap.cpp (positions = barStart + floor(k*num/den), clamped to next bar start; ties earlier)
- [X] T006 [US1] Implement snapped Move/Resize in RollGesture::move (pressed note's start or end from total displacement; resize keeps >= one grid step) in src/pianoroll/gesture.cpp

## Phase 4: User Story 2 - no drift (P1)

- [X] T007 [US2] Tests in pianoroll_snap_check: idempotence for every tick, 10,000 forward/back grid-step round trips, 2,000 intermediate drag moves, nudgeGrid +1/-1 round trip; implement RollGesture::nudgeGrid in src/pianoroll/gesture.cpp

## Phase 5: User Story 3 - override (P2)

- [X] T008 [US3] Implement setSnapOverride (inverts for the gesture) in gesture.cpp; widget: LayeredRollWidget::setSnapSettings/snapSettings, Alt per mouse event, Left/Right via nudgeGrid when snapping, division lines (divisionLines, min 4 px) in the Grid layer, grid text in the accessible description, in src/gui/pianoroll_raster.h/.cpp

## Phase 6: User Story 4 - quantize preview (P2)

- [X] T009 [US4] Implement Timing validation/apply/label ("Quantize N notes") in src/pianoroll/edit.cpp and quantizePreview/quantizeEdit/divisionLines in src/pianoroll/snap.cpp; core tests: preview read-only, changes/unchanged, strength rounding toward grid, ends, bad strength, missing note, apply == preview, undo byte-identical, locked/bad timing refused
- [X] T010 [US4] Widget previewQuantize/applyQuantize/cancelQuantize (dashed overlay outlines, summary text, discarded on scene change) in src/gui/pianoroll_raster.h/.cpp
- [X] T011 [US4] Add tests/gui/test_layered_roll_snap.cpp (offscreen with StudioDocument + LayeredRollEditor: snapped drag lands on grid, Alt drag unsnapped, Right nudges by grid, quantize preview changes nothing then apply = one undo step, division lines present at 1/16, accessible description mentions grid)

## Phase 7: Polish

- [X] T012 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll|timeline" -j 16; core-only build and ctest; save .autonomy/evidence/MG-417/verification.log

Optional real validation (not part of this feature's evidence): owner walkthrough of snapping feel at different zoom levels.

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish. T001/T002 parallel.

## Phase 8: Convergence

- [X] T013 Add Qt-free checks of divisionLines to tests/core_standalone/pianoroll_snap_check.cpp: lines only between beat lines, at least 4 px apart, inside the width, omitted (flag) when too dense, count bounded by the width per FR-008 and NFR-002 (partial)
- [X] T014 Test LayeredRollEditor::cancelQuantize in tests/gui/test_layered_roll_snap.cpp (preview cleared, song unchanged, apply refused afterwards) per US4 "or cancels" (partial)
- [X] T015 Record in the converge evidence that the quantize API lives on LayeredRollEditor (it needs the song; the widget only shows the overlay) per plan: Qt quantize API (contradicts: plan names the widget)
