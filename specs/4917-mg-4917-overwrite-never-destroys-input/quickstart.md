# Quickstart: MG-4917

1. Build `midigenesis`, `midigenesis_studio_core`, `midigenesis_ws` and the studio check programs.
2. `ctest -R "^cli\."`, offscreen. The lines to look for are section 5 of `tests/cli/output_never_input.cmake` and the blocks named MG-4917 in the scripts for range, audibility,
   listening and chart calibration.
3. By hand: `midigenesis studio snapshot --input song.mid --out song.mid --overwrite`. Expected: exit 2, `the output names the song: song.mid`, the file unchanged.
4. The plants `C:/GIT/MidiGenesis-tmp/w-4754/P4917-*.patch` turn these tests red (tasks.md names which).
