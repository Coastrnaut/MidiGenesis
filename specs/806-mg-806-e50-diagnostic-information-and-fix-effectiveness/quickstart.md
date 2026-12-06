# Quickstart: MG-806

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e50)$"`.
- Run of record (after MG-769): `python -I scripts/experiments/run_experiment.py E50 --bin-root <evidence build>` from a
  clean tree; commit docs/lab/engineering/rounds/round6/results/E-50/ (result.md, manifest.json, per-code.json).
