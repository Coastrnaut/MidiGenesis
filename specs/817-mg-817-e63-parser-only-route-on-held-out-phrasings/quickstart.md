# Quickstart: E63

1. Test (pre-build, development fixtures): from the slot root, through the build token,
   `ctest --preset agent-ninja-release -R "^research\.r6_e63$" --timeout 900`. Expected: `r6_e63: OK` (simulated CLI
   cases for support, null, contrary, sealed holdout, Round 1 grammar, hint exclusion, crash; a bounded dry run on a
   planted root with a synthetic stand-in holdout).
2. Run of record (after MG-769 and MG-776 only): `python -I scripts/experiments/run_experiment.py E63 --bin-root
   <main>/out/r6-evidence/<commit>`; expected result under docs/lab/engineering/rounds/round6/results/E-63/ with a
   manifest and the raw p.
