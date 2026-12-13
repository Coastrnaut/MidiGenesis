# Quickstart: MG-1982

Tests (deferred to the final test run):
`ctest --preset agent-ninja-release -R "^(mgl\.(flagged_without_notes|flagged_plan_is_stored|pitched_drum_bass_clash|identical_output_ranges)|ai\.(subtranslation_fidelity|repair_dropped_material)|analysis\.(motif_operations|theme_recurrence_mgl))$"`

The window and the paid-run client (mocks only): `test_ai_song_flow`, `test_real_validation_connect` and
`core.fullsong_records`.

By hand: write a plan with `SECTION A 4 BARS` and `HARMONY { C | F | G | C }` and no track, then run
`midigenesis mgl compile plan.mgl --out song.mid`. It prints `flag: song.no_notes: ...` and still writes the file.
