# Quickstart: E58

- Test: `ctest --preset agent-ninja-release -R "^research\.r6_e58$"` -> `r6_e58: OK (n checks)` (skip line without
  midigenesis_ws).
- Run of record (after MG-769, outside ctest): `python -I scripts/experiments/run_experiment.py E58 --bin-root
  <main>/out/r6-evidence/<commit>` -> results/E-58/ with result.md and the four JSON tables.
