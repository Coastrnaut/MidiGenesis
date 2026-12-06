# Quickstart: MG-798

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e41)$"`.
- Run of record (after MG-769): `python -I scripts/experiments/run_experiment.py E41 --bin-root <evidence build>` from a
  clean tree; commit docs/lab/engineering/rounds/round6/results/E-41/ (result.md, manifest.json, pairs.json).
