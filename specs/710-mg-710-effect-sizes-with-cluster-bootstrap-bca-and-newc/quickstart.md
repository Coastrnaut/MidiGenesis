# Quickstart: MG-710

1. `python -I tests/r6/stats/test_effects.py --evidence .autonomy/evidence/MG-710/effects-selftest.json` prints
   `r6_stats_effects: OK` (published values, hand computations, planted 8 x 10 clustered table, eight fields per row).
2. `ctest --preset agent-ninja-release -R "^governance\.r6_stats_(effects|parity|power)$"` passes (parity unchanged).
3. Expected: the clustered interval of the planted table is strictly wider than the case-level one.
