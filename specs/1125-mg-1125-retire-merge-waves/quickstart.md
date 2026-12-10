# Quickstart: MG-1125 validation (own build tree)

1. `ctest -R "^governance\.r8_wave_rows$"` -> the self-test catches 4 planted rows; the check passes when no waves exist yet.
2. For each wave, run `ctest -R "^governance\.r8_(wave_rows|fold_readers)$"` -> pass. Then run the count check on the wave commit -> a new record with a lower total.
3. Final check: `mg_repo_check wave-rows --record` -> every counted path at the head has a row.
