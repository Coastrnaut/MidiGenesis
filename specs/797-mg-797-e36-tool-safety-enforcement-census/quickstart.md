# Quickstart: MG-797

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e36)$"`.
- Run of record (after MG-769): `python -I scripts/experiments/run_experiment.py E36 --bin-root <evidence build>` from a
  clean tree; commit docs/lab/engineering/rounds/round6/results/E-36/ (result.md, manifest.json, cases.json).
