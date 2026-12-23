# Quickstart: MG-4126

    ctest --preset agent-ninja-release --timeout 900 -V -R "^(test_active_track_kept_after_edit|test_roll_additions|test_track_manager_panel|test_theme_tokens)$"

Expected: 6 cases pass and "planted fault (the active track replaced by the first when the layers are handed over): caught". With
the patch planted-fault-4126.patch applied and MG_PLANT_4126_FIRST_TRACK set, drawTwiceOnSecondTrack and both editUndoRedo cases fail.
