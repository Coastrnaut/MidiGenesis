# Quickstart: check MG-4479

Prerequisites: a Release build of `midigenesis_ws` in the slot the lead names (no build before then).

1. Run the feature test: `ctest --preset agent-ninja-release -R "^cli\.studio_lock_by_name_mg4479" --output-on-failure`.
   Expected: `lock_by_name: OK`.
2. By hand, on a song with tracks 1 Drums, 2 Bass, 3 "2nd Guitar":
   `midigenesis_ws studio lock add --kind track --track "2nd Guitar" --project DIR --base-revision REV --json`.
   Stage 1: exit 5, the message names `--track` and `2nd Guitar`, `studio lock list` shows no lock.
   Stage 2: exit 0, the answer names `'2nd Guitar'`, `studio lock list` shows track 3 only.
3. Plants: apply each `mg-4479-plant-NN-*.patch`, build, run step 1 (red with its own failure), revert, run again (green).
   Logs go to `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4479/`.
