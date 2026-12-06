# Quickstart: MG-718

- `python -I tests/r6/metamorphic/stats/test_construct_stats.py --part construct` prints `r6_construct_stats: OK`.
- `python -I tests/r6/metamorphic/stats/test_construct_stats.py --part mtmm` prints `r6_mtmm_stats: OK`.
- `ctest --preset agent-ninja-release -R "^(governance\.r6_construct_stats|governance\.r6_mtmm_stats)$"` passes (2 tests).
