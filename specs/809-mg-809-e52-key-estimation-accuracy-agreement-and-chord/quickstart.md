# Quickstart: MG-809

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e52)$"` (simulated CLI + slot dry run).
- Run of record (after MG-769, MG-721): `python -I scripts/experiments/run_experiment.py E52 --bin-root <evidence build>`
  from a clean tree; commit docs/lab/engineering/rounds/round6/results/E-52/.
