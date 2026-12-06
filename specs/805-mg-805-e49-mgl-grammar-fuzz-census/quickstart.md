# Quickstart: MG-805

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e49)$"` (simulated CLI + bounded slot dry run).
- Run of record (after MG-769): `python -I scripts/experiments/run_experiment.py E49 --bin-root <evidence build>` from a
  clean tree; commit docs/lab/engineering/rounds/round6/results/E-49/ (result.md, counterexamples/).
