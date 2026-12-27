# Implementation Plan: Active track kept after an edit (MG-4126)

**Branch**: `fix/mg-4126-active-track` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The shell's layer model (`StudioShell::layers_`) is handed to the roll on every Track manager `layersChanged` (every document change).
Its active track is the first track and never follows the person. Before the hand-over the shell now sets its model's active track to
the roll's (`layers_.setActive(rollEditor_->layers().active())`, src/gui/studio_shell.cpp, the `layersChanged` handler). `setActive`
refuses a deleted or hidden track, and the model's own next visible track stands then. The restored-view path (applyViewSession)
builds its own model from the roll's and is unchanged.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (mg_gui); mg_core untouched
**Testing**: tests/gui/test_active_track_kept_after_edit.cpp (mg_studio_tests, offscreen, real studio window)
**Constraints**: no local build (the processor is full): built and run in batch P's tree; compile checked by reading
**Scope**: one handler, one test

## Constitution Check

- Studio rules: one durable document, one undo step per edit; nothing changes in the song model. Pass.
- Tests: real window, planted fault (today's hand-over). Pass.

## Project Structure

```text
src/gui/studio_shell.cpp                          layersChanged handler: keep the roll's active track
tests/gui/test_active_track_kept_after_edit.cpp   6 cases
```

## Results

Batch P, integration tree `integ/w1-batch-p` (gated as fb5dd0b012); logs copied to C:/GIT/MidiGenesis-tmp/batch-p-logs/.

- Build: the test needed its `.moc` include (228ab609f4, AutoMoc refused the Q_OBJECT class without it); then mg_studio_tests
  built (rc 0) after a re-configure for the new file.
- Clean run (pt1.log, 193 targeted tests, 17:07): test_active_track_kept_after_edit Passed 4.17 s, test_roll_additions Passed,
  test_track_manager_panel Passed, test_theme_tokens Passed.
- Planted fault (all-plants.patch, `MG_PLANT_4126_FIRST_TRACK`: the hand-over skips `layers_.setActive`, as before MG-4126;
  plant-k4126.log): test_active_track_kept_after_edit fails in drawTwiceOnSecondTrack (Compared values are not the same),
  editUndoRedoKeepThirdClassic and editUndoRedoKeepThirdFolder (after the edit: active 1, scope focus:1, want 3) and
  colourStillReachesRoll (active 1, want 3); deletedOrHiddenGivesAnother and plantedFirstTrack pass, as expected (they do not
  depend on the hand-over keeping the track). Control with no plant variable (plant-control.log): Passed 4.00 s.
- The plant was taken back (`git apply -R`), the tree rebuilt and `git diff` was empty before the final tip.
