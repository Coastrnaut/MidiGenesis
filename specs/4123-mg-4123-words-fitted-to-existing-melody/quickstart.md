# Quickstart: MG-4123 (run from the combined drop, no own build)

1. `ctest -R "^core\.mg4123\.|^test_mg4123_lyric_fit_dialog$|^core\.lyric_(prosody|setting)"`
   - `core.mg4123.fit`: 4/4, 3/4 and 6/8 melodies: groups, share, left-out names; every note unchanged; export has one
     FF 05 per set syllable at the expected ticks; the song without the entry exports the same bytes.
   - `core.mg4123.cli`: `studio lyric fit` on a memory workspace: one version, notes unchanged, report text and JSON,
     dry run writes nothing, unknown track and bad words exit 5, stale base refused.
   - `test_mg4123_lyric_fit_dialog`: Fit shows the report and changes nothing; Save makes one version; empty part.
2. Planted faults (one at a time, then restore):
   - replace the part's notes as `applyLyric` does (the `--lyrics` route) inside fitLyricToTrack → notes-unchanged
     checks fail in all three tests;
   - drop the left-out names → report checks fail;
   - skip the lyric events in compositionToSmf → export checks fail;
   - treat every eighth as strong → the 3/4 and 6/8 shares fail.
