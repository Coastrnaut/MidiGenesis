# Quickstart: E17 seam baseline (MG-785)

1. Test (pre-build evidence): from the slot root
   `ctest --preset agent-ninja-release -R "^research\.r6_e17$" --output-on-failure` → `r6_e17: OK`.
2. Direct: `python -I tests/r6/e17/test_e17.py` → planted cases for B1, B3, M4a, M6, pairs, MG-766-off, sep/1,
   exploratory hash and route refusal all pass.
3. Refusal dry run on the slot build (no seam values read): `python -I scripts/experiments/run_experiment.py E17
   --dev-bin build/windows-msvc-ninja/Release --dry-run` → `not_estimable: studio_route_missing` until MG-891.
4. Run of record (blocked on MG-769, MG-890, MG-891): `run_experiment.py E17` on the evidence build.
