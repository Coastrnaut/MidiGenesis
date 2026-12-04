# Quickstart: MG-646 validation

1. Build: `cmake --build --preset windows-msvc-release -j 8` (below-normal priority per P5).
2. Regenerate the export when the registry changes: `build/windows-msvc/Release/mg_core_tests.exe metric_tool write-docs docs/metrics`
   (runner path as produced by the build; `core.metric_baseline` reports staleness).
3. Regenerate the table: `python -I scripts/metric_validity_table.py write`.
4. Check: `ctest --preset windows-msvc-release -R "^(core\.r6_metric_validity|governance\.r6_metric_validity_table)" -j 8`
   -> 2 tests pass. Also `-R "^(core\.metric_|core\.song_metrics|test_metric_)"` stays green.
5. Expected table counts: 118 metrics, 5 checked, 0 literature-only, 113 unchecked.
