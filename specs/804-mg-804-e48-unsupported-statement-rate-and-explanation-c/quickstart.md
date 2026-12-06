# Quickstart: E48 (MG-804)

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^research\.r6_e48$"`: simulated checkers (perfect, blind to contradictions,
   over-flagging), stage-2 gate, stand-in stored items, planted mock, consistency totals, no network or process imports,
   and a bounded dry run of the real entry with the slot binaries (never of record).
3. Run of record (after MG-769, open): `python -I scripts/experiments/run_experiment.py E48 --bin-root <evidence
   build>` from a clean tree with the recorded corpus present; commit docs/lab/engineering/rounds/round6/results/E-48/.
