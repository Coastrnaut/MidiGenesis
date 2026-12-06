# Quickstart: MG-793

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e34)$"` (simulated CLI + slot dry run).
- Run of record (after MG-769): `python -I scripts/experiments/run_experiment.py E34 --bin-root <evidence build>` from a
  clean tree; commit docs/lab/engineering/rounds/round6/results/E-34/ (with cases.jsonl).
