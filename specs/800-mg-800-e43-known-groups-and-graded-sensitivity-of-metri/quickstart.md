# Quickstart: E43

1. Dev check: `ctest --preset agent-ninja-release -R "^research\.r6_e43$"` (simulated CLI, then a dry run of the real
   entry on a planted root with a synthetic stand-in holdout and the slot binaries; prints `r6_e43: OK`).
2. Run of record (after MG-769 and the MG-776 unseal, clean tree):
   `python -I scripts/experiments/run_experiment.py E43 --bin-root <main>/out/r6-evidence/<commit>`; expect result.md,
   songs.json, metrics.json and levels-manifest-h.json under docs/lab/engineering/rounds/round6/results/E-43/.
