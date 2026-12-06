# Quickstart: drift check

1. `python -I scripts/experiments/evidence.py tables` (MG-821) renders the fragments.
2. `python -I scripts/experiments/evidence.py drift-check`
3. Today (no markers in the manuscript): `"outcome": "clean"`, coverage 0, warning `no r6 marker in the manuscript`.

Tests: `ctest --preset agent-ninja-release -R "^governance\.r6_drift_"` (three tests).
