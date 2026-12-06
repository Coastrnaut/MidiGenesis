# Quickstart: E02

1. Dev check: `ctest --preset agent-ninja-release -R "^research\.r6_e02$"` (simulated CLI with planted effects, then a
   dry run of the real entry on two R6-004 songs and one seed with the slot binaries; prints `r6_e02: OK`).
2. Run of record (after MG-769, clean tree): `python -I scripts/experiments/run_experiment.py E02 --bin-root
   <main>/out/r6-evidence/<commit>`; expect result.md, ablations.json, realisations.json, pairs.json, offtarget.json and
   redteam.json under docs/lab/engineering/rounds/round6/results/E-02/; S1/S2 need the recorded MG-286 sources.
