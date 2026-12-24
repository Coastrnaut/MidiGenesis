# How to check it

By program (offscreen, no provider), from the slot root after a build of `mg_studio_tests`:

    ctest --preset agent-ninja-release -R "^(test_save_keeps_the_song|test_composer_session|test_song_not_replaced|test_other_song_asks|test_new_song_unsaved|test_develop_idea_task_path|backlog\.mg_4457\.ac0[1-3])$"

By hand:

1. Start the studio, compose offline, File > Save as `A.mgproj`. Note the file's time and size.
2. Compose again, then press Ctrl+S. The file window opens, without a name. Save as `B.mgproj`. `A.mgproj` is unchanged.
3. Edit > Undo until the first song is back, Ctrl+S: the file window opens again. Cancel. Both files are unchanged.
4. Open `A.mgproj`, change a note, Ctrl+S: no window, the file is written.
