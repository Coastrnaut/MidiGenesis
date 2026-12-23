# How to check it

By program (offscreen, no provider), from the slot root after `cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests`:

    ctest --preset agent-ninja-release -R "^(test_save_keeps_the_song|test_new_song_unsaved|test_other_song_asks|backlog\.mg_4434\.ac0[1-4])$"

By hand:

1. Start the studio, Compose offline, do not save. Start Compose again and at once close the window.
2. Answer Save. Wait with the file window open until Compose has ended, then choose a file.
3. The studio stays open and says that the song changed; there is no file; Edit > Undo gives the first song.
4. Close again: the question comes for the song shown now. Save with a file: the studio closes, and the file holds that song.
5. The same with File > New and with File > Save.
