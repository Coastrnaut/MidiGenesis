# Quickstart: E04

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e04)$"` (simulated CLI, bounded real run, dry run
  through the runner; expects `not_run: method_not_validated` until MG-721 lands).
- Run of record (after MG-769 and MG-721, on the R6-230 evidence build):
  `python -I scripts/experiments/run_experiment.py E04` -> docs/lab/engineering/rounds/round6/results/E-04/
  (result.md, cases.json, manifest). Expected: about 4,000 studio calls, 0 network contacts.
