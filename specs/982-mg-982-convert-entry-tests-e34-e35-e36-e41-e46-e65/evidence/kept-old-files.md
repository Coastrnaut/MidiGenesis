# MG-982 old test files (kept)

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. T032 (amendments/001.md section 3): no old file is deleted, because every one is imported by its equivalence harness. The mutation proof (evidence/mutation.log) ran on these files in place.

| old file | status |
|---|---|
| tests/r6/e34/test_e34.py | kept: imported as `OLD` by tests/r6/e34/test_e34_entry.py (research.r7_equiv_e34); residual_e34.py cites its lines |
| tests/r6/e35/test_e35.py | kept: imported as `OLD` by tests/r6/e35/test_e35_entry.py (research.r7_equiv_e35); the dry run is converted (test_e35_dry_run.cpp) |
| tests/r6/e36/test_e36.py | kept: imported as `OLD` by tests/r6/e36/test_e36_entry.py (research.r7_equiv_e36); the dry run is converted (test_e36_dry_run.cpp) |
| tests/r6/e41/test_e41.py | kept: imported as `OLD` by tests/r6/e41/test_e41_entry.py (research.r7_equiv_e41) |
| tests/r6/e46/test_e46.py | kept: imported as `OLD` by tests/r6/e46/test_e46_entry.py (research.r7_equiv_e46); the dry run is converted (test_e46_dry_run.cpp) |
| tests/r6/e65/test_e65.py | kept: imported as `OLD` by tests/r6/e65/test_e65_entry.py (research.r7_equiv_e65); the dry run is converted (test_e65_dry_run.cpp) |

OLD_HARNESS in tests/r6/experiments.cmake and tests/r6/eNN/eNN.cmake is kept as provenance.
