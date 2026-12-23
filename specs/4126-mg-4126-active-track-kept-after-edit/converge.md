# Converge: MG-4126 (2026-12-22, batch P, by reading)

Outcome: no gap. Checked 5 FR, 5 SC and the acceptance scenarios of US1-US3 against the code and the test, by reading. Test:
tests/gui/test_active_track_kept_after_edit.cpp (mg_studio_tests, the real studio window offscreen); clean and planted runs in
plan.md Results.

| Item | Met by (code) | Test (tests/gui/test_active_track_kept_after_edit.cpp) | Gap |
|------|---------------|--------------------------------------------------------|-----|
| FR-001 | src/gui/studio_shell.cpp:951-956, the `layersChanged` handler sets `layers_` active to the roll's active track before `setLayers` | :133-145 drawTwiceOnSecondTrack; :212-237 editUndoRedo | none |
| FR-002 | studio_shell.cpp:956 `setLayers(layers_)` still hands over colours, visibility and order; :958 applyTheme | :148-166 colourStillReachesRoll (#1565C0 reaches the roll, the third track stays active) | none |
| FR-003 | src/pianoroll/layers.cpp:103-113 `setActive` refuses an unknown or hidden track, so the model's own next visible track stands | :167-198 deletedOrHiddenGivesAnother (hidden by a restored view, then deleted in the Track manager) | none |
| FR-004 | one handler for both song kinds; applyViewSession (studio_shell.cpp:2308) unchanged | :146-147 classic and folder; :217 `attached() == folder`; :170-180 a restored view | none |
| FR-005 | the real window (Rig) | :199-210 plantedFirstTrack (in-test plant); the product plant `MG_PLANT_4126_FIRST_TRACK` fails 4 cases (plan.md Results) | none |
| SC-001 | as FR-001 | :141-142 bass + 2, lead unchanged | none |
| SC-002 | as FR-001/004 | :222-236 edit, Undo, Redo kept, and the next note goes into the third track, both song kinds | none |
| SC-003 | as FR-002 | :162-165 | none |
| SC-004 | as FR-003 | :177-179 hidden, :197 deleted | none |
| SC-005 | as FR-005 | :209 and the product plant | none |
| US1 AC1 | as FR-001 | :133-145 | none |
| US2 AC1-2 | as FR-001/004 | :146-147, :212-237 | none |
| US3 AC1-3 | as FR-002/003 | :148-198 | none |
