# Quickstart: MG-902

From the slot root, after an agent-ninja-release build (B = build/windows-msvc-ninja/Release):

1. Reference files: `$B/mg_core_tests.exe r7_stats_check adjust tests/r6/stats/reference` and `... bootstrap ...`
   print `r7_stats_adjust: OK` / `r7_stats_bootstrap: OK`.
2. Draw order: `$B/mg_core_tests.exe r7_stats_check draw_order tests/r6/stats/r7/pins` prints `r7_stats_draw_order: OK`
   (percentile, cluster, BCa through the functions; permutation flips).
3. Commands: `$B/midigenesis_studio_core.exe studio stats adjust --params '{"correction": "holm", "p": [0.01, 0.04]}' --json`
   and `studio stats bootstrap --params '{"method": "bca", "units": [1, 2, 3, 5, 8]}' --resamples 200 --json`
   (QT_QPA_PLATFORM=offscreen, Qt bin on PATH).
4. Captures and refusals: `ctest --preset agent-ninja-release -R cli.r7_stats_` (through the build token).
5. Parity: `python -I tests/r6/runner/test_stats_parity.py --core-tests $B/mg_core_tests.exe --studio-core $B/midigenesis_studio_core.exe`.
