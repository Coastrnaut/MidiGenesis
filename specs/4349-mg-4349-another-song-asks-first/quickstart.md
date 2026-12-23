# How to check it

By program (offscreen, no provider), from the slot root after `cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests`:

    ctest --preset agent-ninja-release -R "test_other_song_asks|backlog.mg_4349"

By hand:

1. Start the studio, Compose offline, do not save. The title shows a star.
2. File > Open..., choose a `.mgproj`. The question comes. Cancel: the song, Undo and the star are as before.
3. The same for a recent song on the start screen and for File > New song....
4. Answer Save, choose a file: the file holds the song, then the other one is shown.
5. Answer Discard: the question said that Undo cannot bring the song back; Edit > Undo is off.
