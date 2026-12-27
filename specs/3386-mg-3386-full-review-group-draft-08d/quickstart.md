# Quickstart: MG-3386

1. Build `mg_core_tests factory_run_check` (Release, -j 5, build token).
2. `ctest -N -R "<regex from plan.md>"`, then the regex through the test token.
3. Expected: `factory_run_check: OK`; each planted fault prints its FAIL line when switched on.
