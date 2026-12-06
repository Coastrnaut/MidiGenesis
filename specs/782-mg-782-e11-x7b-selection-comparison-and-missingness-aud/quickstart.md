# Quickstart: MG-782

1. `ctest --preset agent-ninja-release -R "^research\.r6_e11$"` -> passes (simulated CLI cases + dry run of the real
   entry, `not_estimable` until MG-720).
2. Run of record (after MG-769, through MG-786): `python -I scripts/experiments/run_experiment.py E11 --bin-root
   <main>/out/r6-evidence/<commit>`.
