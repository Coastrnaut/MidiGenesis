# Quickstart: E56

1. Dev check: `ctest --preset agent-ninja-release -R "^research\.r6_e56$"` (simulated CLI over a synthetic corpus,
   then a dry run of the real entry with the slot binaries; prints `r6_e56: OK`).
2. Run of record (after MG-769, clean tree, recorded sources present):
   `python -I scripts/experiments/run_experiment.py E56 --bin-root <main>/out/r6-evidence/<commit>`; expect result.md,
   cells.json, arms.json, x8.json under docs/lab/engineering/rounds/round6/results/E-56/ and zero provider calls.
