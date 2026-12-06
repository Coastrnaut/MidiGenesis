# Quickstart: E08

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e08)$"` (simulated CLI, bounded real run of 6 histories,
  runner dry run expecting `not_run: method_not_validated` until MG-721).
- Run of record (after MG-769 and MG-721, R6-230 evidence build): `python -I scripts/experiments/run_experiment.py E08`
  -> docs/lab/engineering/rounds/round6/results/E-08/ (result.md, histories.json, manifest).
