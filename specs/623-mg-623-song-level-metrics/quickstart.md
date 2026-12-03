# Quickstart: validate MG-623

Prerequisites: slot configured (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`).

1. Build: `cmake --build --preset windows-msvc-release -j 16` and `cmake --build --preset windows-msvc-core-release -j 16`.
2. Known answers: `ctest --preset windows-msvc-release -R "^core\.song_metrics$"` (also in the core preset).
   Expected fixtures: all-chord-tone melody -> fit 1.0; 3 of 4 strong beats -> 0.75; 3/4 counts beat 1 only;
   tensions {2} turn ninths into chord tones; identical and transposed choruses -> recurrence 1.0; verse = hook ->
   distinctiveness 0; 160-bar no-section fixture -> 20 blocks, contrast confidence 1.0; plan-matching energy -> 1.0;
   flat plan -> unknown.
3. Lab parity: `ctest --preset windows-msvc-release -R "^oracle\.song_fit$" -V` -> per-track deltas <= 0.02 on the
   eight lab songs and probe contrast confidence > 0.
4. Catalogue: `ctest --preset windows-msvc-release -R "^core\.metric_(baseline|catalog_target)$"`; read
   `docs/metrics/metric-catalog.md` rows `song.*` (kind descriptor/guard, source S1114..S1121).
5. Regressions: `ctest --preset windows-msvc-release -R "metric|analysis|mcp|oracle"`.
