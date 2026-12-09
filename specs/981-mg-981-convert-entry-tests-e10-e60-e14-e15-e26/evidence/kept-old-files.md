# MG-981 old test files (kept or deleted)

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. T030 (amendments/002.md section 4) deletes, in the commit of the mutation proof (evidence/mutation.log), every old file no equivalence harness imports. Only E10 qualifies; the proof read it from the parent of that commit.

| old file | status |
|---|---|
| tests/r6/e10/test_e10.py | deleted with the mutation proof (T030): no harness imports it (research.r7_equiv_e10, tests/r6/r7/equiv_m6.py, loads only the oracle export) |
| tests/r6/e60/test_e60.py | kept: imported as `OLD` by tests/r6/e60/test_e60_entry.py (research.r7_equiv_e60) |
| tests/r6/e14/test_e14.py | kept: imported as `OLD` by tests/r6/e14/test_e14_entry.py (research.r7_equiv_e14) |
| tests/r6/e15/test_e15.py | kept: imported as `T` by tests/r6/e15/test_e15_entry.py (research.r7_equiv_e15); residual_e15.py and test_e15_dry_run.cpp cite its lines |
| tests/r6/e26/test_e26.py | kept: imported as `T` by tests/r6/e26/test_e26_entry.py (research.r7_equiv_e26) |

OLD_HARNESS in tests/r6/experiments.cmake is kept as provenance (as for E59, E01, E07 and E44).
