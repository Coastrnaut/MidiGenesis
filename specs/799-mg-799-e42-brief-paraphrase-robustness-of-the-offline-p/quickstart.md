# Quickstart: E42

- Test: `ctest --preset agent-ninja-release -R "^research\.r6_e42$"` -> `r6_e42: OK (n checks)` (skip line without
  midigenesis_ws).
- Run of record (after MG-769, outside ctest): `python -I scripts/experiments/run_experiment.py E42 --bin-root
  <main>/out/r6-evidence/<commit>` -> results/E-42/ with result.md, pairs.json, agreement.json.
