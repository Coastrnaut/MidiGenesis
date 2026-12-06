# Quickstart: E32 (MG-792)

- Test (no product binary): `ctest --preset agent-ninja-release -R "^research\.r6_e32$"` (or windows-msvc-release);
  expected `r6_e32: OK`.
- Dry run on a development build: `python -I scripts/experiments/run_experiment.py E32 --dry-run` refuses with
  `route_missing` naming the missing studio steps until the route exists (expected on main 2026-12-06).
- Run of record (after MG-768, MG-769 and the route items):
  `python -I scripts/experiments/run_experiment.py E32 --bin-root {main}/out/r6-evidence/<commit>`; result under
  docs/lab/engineering/rounds/round6/results/E-32/.
