# Quickstart: MG-714

1. `python -I tests/r6/stats/test_multiverse.py` prints `r6_multiverse: OK` (planted robust, fragile and mixed
   labels; no change to result.json; writes only the two curve files; 512 sampling reproducible; refusals exit 2).
2. `ctest --preset agent-ninja-release -R "^governance\.r6_multiverse$"` passes.
3. On a results folder: `python -I scripts/experiments/stats.py multiverse docs/lab/engineering/rounds/round6/results/E-NN --declaration decl.json`.
