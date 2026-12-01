# Tasks: MG-424 Expression lanes

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/expression-contract.md](contracts/expression-contract.md), [research.md](research.md)
**Tests**: Required (test-first, Round 3 rules).

## Phase 1: Setup

- [X] T001 Register `core.pianoroll_expression` in tests/pianoroll.cmake (tests/gui/test_expression_lane.cpp via the gui glob)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/pianoroll_expression_check.cpp: lane policy over 0..127 vs `exporter::isReservedController` and "0..119"; drawLine examples ("Sustain {0, 127}", "PitchBend -8192..8191"); validation codes; ArticulationSet edit
- [X] T003 Record the red-phase log in .autonomy/evidence/MG-424/red-phase.log
- [X] T004 Create include/midigenesis/pianoroll/expression.h and src/pianoroll/expression.cpp; append `EditKind::ArticulationSet`, `NoteEdit::articulation` and `EditSink::submitExpression` in include/midigenesis/pianoroll/edit.h and src/pianoroll/edit.cpp

## Phase 3: User Story 1 - Draw controller curves (P1)

- [X] T005 [US1] Add apply-vs-oracle and randomized >= 2,000 edit sequences (span replacement, other lanes and program changes untouched, undo) to tests/core_standalone/pianoroll_expression_check.cpp
- [X] T006 [US1] Implement drawLine / drawEdit / eraseEdit / validate / apply in src/pianoroll/expression.cpp

## Phase 4: User Story 2 - Reserved controllers (P1)

- [X] T007 [US2] Exhaustive policy check and refusal of edits naming reserved controllers (song unchanged) in tests/core_standalone/pianoroll_expression_check.cpp; `checkLane` in src/pianoroll/expression.cpp

## Phase 5: User Story 3 - Order and export (P1)

- [X] T008 [US3] Canonical order after each random edit; written-and-reread full-song SMF equals the song's controller events per track in order, controllers before note-ons at equal ticks; production export ok; in tests/core_standalone/pianoroll_expression_check.cpp

## Phase 6: User Story 4 - Articulation (P2) and widget

- [X] T009 [US4] Articulation edits with keyswitch-basic and cc-basic maps vs an independent change count in tests/core_standalone/pianoroll_expression_check.cpp
- [X] T010 [US4] Write tests/gui/test_expression_lane.cpp (draw CC 11 line, sustain, bend top, Alt erase, reserved refused, Escape, keys 1-6, locked track, undo)
- [X] T011 [US4] Implement src/gui/expression_lane.{h,cpp}; `LayeredRollEditor::submitExpression` in src/gui/pianoroll_edit.{h,cpp}; `LayeredRollWidget::submitExpression`, `song()`, `timeMap()` in src/gui/pianoroll_raster.{h,cpp}

## Phase 7: Polish

- [X] T012 [P] Sources S616, S617 and docs/round3/research/expression-lanes.md; `python -I scripts/research_check.py`
- [X] T013 Release build + targeted ctest (incl. existing production export tests), core-only build + core ctest (-j 16); logs in .autonomy/evidence/MG-424/
- [X] T014 Commit MG-424

## Dependencies

T001 -> T002 -> T003 -> T004 -> US1 -> US2 -> US3 -> US4 -> T013 -> T014; T012 parallel.

## Optional real validation (not claimed)

- Importing the exported files into a DAW; listening. Not performed.
