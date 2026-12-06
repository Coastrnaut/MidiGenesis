# Quickstart: E09

- Test: `ctest --preset windows-msvc-release -R "^(research\.r6_e09)$"` (simulated CLI plus a bounded dry run).
- Dry run: `python -I scripts/experiments/run_experiment.py E09 --dev-bin build/windows-msvc-ninja/Release` (never of
  record).
- Run of record (after MG-769, through MG-786): `python -I scripts/experiments/run_experiment.py E09 --bin-root
  <main>/out/r6-evidence/<commit>`; expect result.md, per-metric.json and manifest.json under
  docs/lab/engineering/rounds/round6/results/E-09/.
