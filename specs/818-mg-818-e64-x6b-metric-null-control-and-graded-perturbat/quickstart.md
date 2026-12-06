# Quickstart: MG-818

1. `ctest --preset agent-ninja-release -R "^research\.r6_e64$"` -> passes (simulated CLI + bounded dry run of the real
   entry on two songs).
2. Run of record after MG-769 (through MG-786): `python -I scripts/experiments/run_experiment.py E64 --bin-root
   <main>/out/r6-evidence/<commit>`; copy result.md and perturbations.json to
   docs/lab/engineering/rounds/round6/results/E-64/.
