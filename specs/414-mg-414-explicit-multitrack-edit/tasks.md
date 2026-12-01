# Tasks: MG-414 Explicit multitrack edit

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/multiedit-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S505 (NN/g Preventing User Errors: Avoiding Conscious Mistakes) and add MG-414 to S501, S502, S504, S426 informs in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/explicit-multitrack-edit.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_multiedit` (PASS `pianoroll_multiedit_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare `multiTrackScope`, `describeScope`, `describeEdit`, `checkBulkConfirmation` in include/midigenesis/pianoroll/edit.h and `selectAll`, `nudge`, `changeVelocity` in include/midigenesis/pianoroll/gesture.h with stubs
- [X] T004 Write tests/core_standalone/pianoroll_multiedit_check.cpp and record the failing run in .autonomy/evidence/MG-414/red-phase.log

## Phase 3: User Story 1 - choose tracks (P1)

- [X] T005 [US1] Tests: multiTrackScope reasons "not_chosen, hidden, not_editable, track_locked, unknown_track"; token "multi:<id>,<id>"; multi-mode press uses AllEditable within scope; drag across two tracks moves both; tracks outside scope unchanged
- [X] T006 [US1] Implement multiTrackScope in src/pianoroll/edit.cpp

## Phase 4: User Story 2 - scope shown and confirmed (P1)

- [X] T007 [US2] Tests: describeScope/describeEdit exact texts for the fixture; checkBulkConfirmation refuses `pianoroll.scope_unconfirmed` for >1 track without/with stale confirmation, allows single-track edits and focus mode
- [X] T008 [US2] Implement describeScope, describeEdit, checkBulkConfirmation in src/pianoroll/edit.cpp
- [X] T009 [US2] Extend src/gui/pianoroll_edit.h/.cpp (setFocusMode, setMultiTrack, chosenTracks, confirmScope, confirmedToken, scopeDescription; submit checks confirmation then validateEdit; label from describeEdit) and src/gui/pianoroll_raster.h/.cpp (scope banner text, accessible description, Enter -> scopeConfirmationRequested, refusal code scope_unconfirmed -> scopeConfirmationRequired)

## Phase 5: User Story 3 - verification and exact undo (P1)

- [X] T010 [US3] Tests: >= 1,000 randomized bulk edits (multi scope, confirmed) with injected stale targets (lock note, lock track, delete target, move target to another track, change chosen tracks) -> apply fully or not at all; tracks outside scope unchanged; UndoHistory undo after each applied edit gives byte-identical JSON

## Phase 6: User Story 4 - keyboard (P2)

- [X] T011 [US4] Tests: selectAll selects unlocked scope notes only; nudge/changeVelocity produce one clamped edit or None
- [X] T012 [US4] Implement selectAll, nudge, changeVelocity in src/pianoroll/gesture.cpp; key handling (Up/Down, Shift+Up/Down, Left/Right = one beat, +/- velocity 8, Ctrl+A, Enter) in src/gui/pianoroll_raster.cpp
- [X] T013 [US4] Add tests/gui/test_layered_roll_multiedit.cpp (unconfirmed bulk drag refused with description; Enter confirms; bulk drag applied once; keyboard select-all + transpose + shift + velocity each one step; undo exact; banner text names tracks and exclusions)

## Phase 7: Polish

- [X] T014 Release build -j 16; ctest -R "core\.pianoroll_|test_layered_roll"; core-only build and ctest; save .autonomy/evidence/MG-414/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish.

## Implementation Strategy

US1-US3 deliver the acceptance (scope, confirmation, verification, exact undo); US4 adds keyboard paths.
