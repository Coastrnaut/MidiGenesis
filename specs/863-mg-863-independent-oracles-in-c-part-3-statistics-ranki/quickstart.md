# Quickstart: MG-863

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_stats_parity)"   # Total Tests: 2
ctest --preset windows-msvc-release -R "^(governance\.oracle_independence|governance\.r6_oracle_stats_parity|oracle\.(metric_calibration|multiobjective_ranking|study_statistics|validity_statistics|song_fit|rng_reference)|e2e\.reference_song)$" -j 8
ls tests/oracles/*.py   # none (or only the five MG-861 files before it merges)
```
Expected: all pass; parity prints `oracle stats parity: <n>/<n> cases`.
