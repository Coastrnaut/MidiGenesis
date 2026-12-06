# Quickstart (MG-822)

1. Pre-build (no record): `python -I tests/r6/e39/test_e39.py` -> controls labelled robust and fragile, `r6_e39: OK`.
2. `ctest --preset agent-ninja-release -N -R "^(research\.r6_e39)"` -> Total Tests: 1.
3. Run of record (after MG-769 and every listed primary): `python -I scripts/experiments/run_experiment.py E39
   --bin-root <main>/out/r6-evidence/<commit>`; commit results/E-39/.
