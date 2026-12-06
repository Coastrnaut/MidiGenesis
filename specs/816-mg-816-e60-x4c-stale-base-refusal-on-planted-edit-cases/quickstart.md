# Quickstart: E60

- Test: `ctest --preset agent-ninja-release -R "^research\.r6_e60$"` -> `r6_e60: OK (n checks)` (skip line without
  midigenesis_ws).
- Run of record (after MG-769, outside ctest): `python -I scripts/experiments/run_experiment.py E60 --bin-root
  <main>/out/r6-evidence/<commit>` -> results/E-60/ with result.md, cases-result.json and the cases.json copy.
