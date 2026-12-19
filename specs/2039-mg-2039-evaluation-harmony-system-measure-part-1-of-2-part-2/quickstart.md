# Quickstart: MG-2039

1. Build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^evaluation\.chord_fit_span$"`: held E over C then F reads 0.5 (onset 1.0);
   held C reads 1.0; a bar with no chord is uncovered; boundary-free tracks read span = onset.
3. Regression: `ctest --preset agent-ninja-release -R "adherence|song_metrics|autonomy"`.
See [contracts/span-chord-fit.md](contracts/span-chord-fit.md).
