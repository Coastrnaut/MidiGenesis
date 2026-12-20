# Tasks: Piano roll paste modes (MG-3777)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/paste-modes.md](contracts/paste-modes.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0198.ac03_paste_modes_and_undo`).

## Phase 1: Setup

- [ ] T001 Confirm the reuse points (read only): pasteEdit/TrackMapping in include/midigenesis/pianoroll/clipboard.h, validateEdit/applyEdit in src/pianoroll/edit.cpp, UndoHistory in include/midigenesis/core/project.h, LayeredRollEditor::checkStaysVisible in src/gui/pianoroll_edit.cpp

## Phase 2: Foundational (Qt-free)

- [ ] T002 Append EditKind::PasteReplace and EditKind::PasteInsert in include/midigenesis/pianoroll/edit.h; validate (creations as Create; targets as Delete or Move by deltaTick; "edit_empty only when there are no creations"), apply all-or-nothing and label ("Paste (replace) N notes in K tracks, R removed" / "Paste (insert) N notes in K tracks, M moved later") in src/pianoroll/edit.cpp
- [ ] T003 Add PasteMode {Merge, Replace, Insert}, pasteModeName and pasteEdit(..., PasteMode) in include/midigenesis/pianoroll/clipboard.h and src/pianoroll/clipboard.cpp (span = target tracks x [barToTick(bar), barToTick(bar + lastBar - firstBar + 1)))

## Phase 3: User Story 1 - choose how a paste lands (P1)

- [ ] T004 [US1] Write tests/core_standalone/pianoroll_paste_modes_check.cpp (three modes on a planted song, untouched tracks, ring-in note kept, empty span, locked note/track refused, insert past range refused, one UndoHistory undo byte-identical, redo) and register `backlog.cap_0198.ac03_paste_modes_and_undo` in tests/pianoroll.cmake
- [ ] T005 [US1] LayeredRollWidget in src/gui/pianoroll_raster.h/.cpp: setPasteMode/pasteMode/cycle (Ctrl+Alt+V), status "Paste mode: replace.", accessible "paste <mapping>, <mode>", pasteAtBar and duplicate use the mode only for paste (duplicate stays merge), reset to merge on forgetSong
- [ ] T006 [US1] LayeredRollEditor::checkStaysVisible in src/gui/pianoroll_edit.cpp counts the creations of the new kinds as new notes
- [ ] T007 [US1] Slot pasteModes in tests/gui/test_layered_roll_interact.cpp: Ctrl+Alt+V to replace, Ctrl+V, one document change, one undo restores

## Phase 4: Polish

- [ ] T008 Dropped-list row for the new core test (tests/governance/gate_core_step/core-step-dropped-tests.tsv) and keyboard inventory row for Ctrl+Alt+V (tools/repo_check/data/ux/keyboard.md); build and run `backlog.cap_0198.ac03|core.pianoroll_(clipboard|create|edit)|gui.test_layered_roll_(interact|clipboard)` through the tokens
- [ ] T009 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002 → T003 → T004; T005, T006 after T003; T007 after T005; T008, T009 last.

## Parallel example

T004 while T005 is written.

## Implementation strategy

MVP = the two edit kinds and the paste construction with the acceptance check; then the roll's mode.
