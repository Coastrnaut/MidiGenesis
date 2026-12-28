# Quickstart: check the folder for new songs

1. Build `mg_studio_tests` and run `ctest --preset agent-ninja-release -R "mg5250|quick_start|settings_window|simple_mode"`, offscreen. All are green.
2. By hand in the studio, with a test settings file: Settings > Advanced > Folder for new songs. Choose a folder inside one named `OneDrive`: the warning and "Use ...\MidiGenesis Songs" appear. With `--profile` only the warning appears, without that button.
3. Press it, then File > New song: the location is the new folder.
4. Type a sentence for New song with AI: the window names the same folder before anything is sent. Close it without sending.

Expected: the folder is made only with the first song; songs in the old folder are untouched.
