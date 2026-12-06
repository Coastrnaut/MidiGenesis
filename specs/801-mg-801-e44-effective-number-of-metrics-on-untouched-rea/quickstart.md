# Quickstart: E44 (MG-801)

1. Test: `ctest --preset windows-msvc-release -R "^research\.r6_e44$"` (simulated CLI plus a bounded dry run when
   `midigenesis_ws` is built; never of record).
2. Run of record (open, after MG-769): `python -I scripts/experiments/run_experiment.py E44 --bin-root <evidence
   build>` from a clean tree; expected about 1 min of product calls plus the bootstrap; result under
   docs/lab/engineering/rounds/round6/results/E-44/.
3. Expected shape: see [contracts/e44-result.md](contracts/e44-result.md); a void control gives `not_estimable`.
