# Quickstart: songs of earlier runs stay

1. Run an experiment twice with the same songs folder.
2. Each run has its own folder below `<songs folder>/<experiment>/`. The files of the first are unchanged.
3. Open `songs/index.csv`: the columns `arm`, `unit`, `seed` and `model` name the origin of each file.

Tests: `test_real_validation_connect`, `evidence.r7_run_entry`, `r6_runner` (extended; written, not run in this build phase).
