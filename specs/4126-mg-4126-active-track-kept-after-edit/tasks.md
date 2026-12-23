# Tasks: Active track kept after an edit (MG-4126)

**Input**: specs/4126-mg-4126-active-track-kept-after-edit/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: requested (real studio window; planted fault).

## Phase 1: Foundational

- [X] T001 Write tests/gui/test_active_track_kept_after_edit.cpp: drawTwiceOnSecondTrack, editUndoRedoKeepThirdClassic, editUndoRedoKeepThirdFolder, colourStillReachesRoll, deletedOrHiddenGivesAnother, plantedFirstTrack (42bc47fe49)

## Phase 2: User Story 1 and 2 - notes go into the chosen track; edit, Undo and Redo keep it (P1)

- [X] T002 [US1] In the `TrackManagerPanel::layersChanged` handler of `StudioShell::buildShellDocks` (src/gui/studio_shell.cpp) set `layers_` active to the roll's active track (when not 0) before `rollEditor_->setLayers(layers_)` (42bc47fe49)

## Phase 3: User Story 3 - the Track manager still reaches the roll (P2)

- [X] T003 [US3] No code: `TrackLayerModel::setActive` refuses a deleted or hidden track, so the model's own next visible track stands (src/pianoroll/layers.cpp:103-113); applyViewSession (src/gui/studio_shell.cpp) unchanged

## Phase 4: Polish

- [X] T004 Batch P builds mg_studio_tests (re-configure for the new test file) and runs `^(test_active_track_kept_after_edit|test_roll_additions|test_track_manager_panel|test_theme_tokens)$`; with scratchpad planted-fault-4126.patch and MG_PLANT_4126_FIRST_TRACK set, drawTwiceOnSecondTrack and both editUndoRedo cases fail
- [X] T005 Fill plan Results in specs/4126-mg-4126-active-track-kept-after-edit/plan.md from batch P's log

## Dependencies

T001-T003 done; T004 in batch P's tree (no local build); T005 last.
