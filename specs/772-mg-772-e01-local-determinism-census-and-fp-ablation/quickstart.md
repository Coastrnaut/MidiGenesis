# Quickstart: MG-772

1. `ctest --preset agent-ninja-release -R "^research\.r6_e01$"` -> passes (simulated CLI + bounded dry run of the real entry).
2. Run of record after MG-769 (through MG-786): `python -I scripts/experiments/run_experiment.py E01 --bin-root
   <main>/out/r6-evidence/<commit>`.
