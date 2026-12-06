# Quickstart: E35

- Test: `ctest --preset agent-ninja-release -R "^research\.r6_e35$"` -> `r6_e35: OK (n checks)` (skip line without
  midigenesis_ws).
- Run of record (after MG-769, outside ctest): `python -I scripts/experiments/run_experiment.py E35 --bin-root
  <main>/out/r6-evidence/<commit>` -> results/E-35/ with result.md and the three JSON tables.
