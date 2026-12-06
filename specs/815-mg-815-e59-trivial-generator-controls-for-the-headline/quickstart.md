# Quickstart: MG-815

1. `ctest --preset agent-ninja-release -R "^research\.r6_e59$"` -> passes (simulated CLI with planted outcomes + bounded
   dry run of the real entry: `not_estimable` while the studio analysis reports no composite).
2. Run of record after MG-769 (through MG-786): `python -I scripts/experiments/run_experiment.py E59 --bin-root
   <main>/out/r6-evidence/<commit>`; evidence results/E-59/result.md and per-metric.json.
