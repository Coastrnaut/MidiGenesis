# Quickstart: MG-4133

Build: `--target mg_core_tests test_ai_verbs_gui` (named one after another).

Run (offscreen): `ctest --test-dir build/windows-msvc-ninja -C Release -R "^(core\.candidate_records|test_ai_verbs_gui|(core|cli\.studio)\.chart_patch)" -j 8`

Expected: all pass; with P3 the controller-only and bend-only cases fail, with P5 the not-kept case fails.
