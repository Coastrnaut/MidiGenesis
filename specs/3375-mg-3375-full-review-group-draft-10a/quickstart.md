# Quickstart: MG-3375

1. Build `mg_core_tests` (Release, -j 5, build token).
2. `ctest -N -R "<regex from plan.md>"`, then the regex through the test token.
3. Expected: `chord_fit_span_check: OK` and `chord_fit_segments_check: OK`; the adherence fixtures unchanged; each planted fault prints its FAIL line.
4. Regenerate the goldens named in tasks.md; `governance.r6_studio_catalog_docs` passes.
5. By hand: `midigenesis_studio_core studio adherence --plan SONG.mgl --score SONG.mgl --segments` prints one line per track.
