# Quickstart: E05

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e05)$"`.
- Run of record (after MG-769 and MG-721, through MG-786): `python -I scripts/experiments/run_experiment.py E05
  --bin-root <main>/out/r6-evidence/<commit>`; expect result.md, per-class.json, items.json and manifest.json under
  docs/lab/engineering/rounds/round6/results/E-05/.
