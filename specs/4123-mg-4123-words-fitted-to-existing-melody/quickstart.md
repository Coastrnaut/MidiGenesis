# Quickstart: MG-4123 (run from the combined drop, no own build)

1. `ctest -R "^core\.mg4123\.|^test_mg4123_lyric_fit_dialog$|^core\.melody\.lyrics_stress_alignment$|^backlog\.cap_0223\.ac06_lyric_prosody_from_brief$|^core\.r6_studio_catalog_|^governance\.r6_cli_parity|^cli\.r6_parity_golden$|^core\.shell_levels$|^governance\.r8_resources_digests$|^governance\.interface_index$|^governance\.r6_cli_docs$|^(governance|docs)\.r6_studio_action_audit$|^core\.midi_|^core\.r6_studio_edit_ops$"` (the setter's own check is core.melody.lyrics_stress_alignment)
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
3. US5 (2026-12-23): `ctest -R "^core\.mg4123\.fit$|^core\.mgl_compile_guard$|^core\.r6_studio_plan_apply$|^test_mgl_advanced_panel$|^test_workbench_workspace$"`
   Planted faults, as patches beside the build (C:/GIT/MidiGenesis-tmp/spec-handover/), one at a time:
   - planted-4123-words-dropped-silent.patch (the guard does not look at the words) → core.mgl_compile_guard,
     core.r6_studio_plan_apply fittedWordsGuard and test_mgl_advanced_panel fittedWordsNeedSecondApply fail;
   - planted-4123-load-plan-silent.patch (no sentence after Load MGL plan) → test_workbench_workspace
     loadPlanNamesTheDroppedWords fails;
   - planted-4123-left-out-syllable-silent.patch (the export does not name what it leaves out) → core.mg4123.fit
     exportNamesMovedSyllables fails.
