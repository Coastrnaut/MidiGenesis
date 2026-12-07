# Quickstart (MG-825)

1. Pre-build (no record): `python -I tests/r6/e26/test_e26.py` -> planted comparisons and the control, `r6_e26: OK`.
2. `ctest --preset agent-ninja-release -N -R "^(research\.r6_e26)"` -> Total Tests: 1.
3. Run of record (after MG-769 and every other registered entry): `python -I scripts/experiments/run_experiment.py E26
   --bin-root <main>/out/r6-evidence/<commit>`; commit results/E-26/ (result files and census.json).
