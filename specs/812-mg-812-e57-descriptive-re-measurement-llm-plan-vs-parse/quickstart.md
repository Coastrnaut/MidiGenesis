# Quickstart: E57

1. Dev check: `ctest --preset agent-ninja-release -R "^research\.r6_e57$"` (simulated CLI over a synthetic corpus, then
   a dry run of the real entry on one prompt with the slot binaries; prints `r6_e57: OK`).
2. Run of record (after MG-769, clean tree, recorded sources present):
   `python -I scripts/experiments/run_experiment.py E57 --bin-root <main>/out/r6-evidence/<commit>`; expect result.md,
   realisations.json, comparisons.json, controls.json, x8.json under docs/lab/engineering/rounds/round6/results/E-57/.
