# Quickstart: MG-4933

1. Build `mg_core_tests`; run `ctest -R "^core\.full_song_missing_parts$"`. Expected: passed.
2. Apply each of `planted-mg4933-bars-left-out.patch`, `planted-mg4933-parts-joined.patch` (C:/GIT/MidiGenesis-tmp/spec-handover), build, run
   again. Expected: failed. Revert.
3. Run the other tests of tests/orchestration/song_outcome and `^core\.parallel` as before. Expected: passed.
