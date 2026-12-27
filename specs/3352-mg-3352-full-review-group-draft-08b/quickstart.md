# Quickstart: MG-3352

1. Build `mg_core_tests studio_song_stage_status_check` (Release, -j 5, build token).
2. `ctest -N -R "<regex from plan.md>"` lists the tests; then run the regex through the test token.
3. Expected: `studio_song_stage_status_check: OK`; each planted fault prints its FAIL line when switched on.
4. Regenerate the command catalog golden and check `governance.r6_studio_catalog_docs` passes.
