# Quickstart: E47 (MG-803)

1. Build Release (agent-ninja-release) so `midigenesis_ws` exists.
2. `ctest --preset agent-ninja-release -R "^research\.r6_e47$"`: simulated studio outcomes (support, null, contrary,
   not_estimable, a blind class, RT-C05-1 upheld), no network or process imports, and a dry run of the real entry on
   two songs with the slot binaries (never of record; `skip:` without binaries).
3. Run of record (after MG-769, open): `python -I scripts/experiments/run_experiment.py E47 --bin-root <evidence
   build>` from a clean tree; commit docs/lab/engineering/rounds/round6/results/E-47/.
