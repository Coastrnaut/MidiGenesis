# MG-982 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e34/test_e34.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e34/test_e34_entry.py |
| tests/r6/e35/test_e35.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e35/test_e35_entry.py; still runs the dry-run test research.r6_e35_dry_run (not converted) |
| tests/r6/e36/test_e36.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e36/test_e36_entry.py; still runs the dry-run test research.r6_e36_dry_run (not converted) |
| tests/r6/e41/test_e41.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e41/test_e41_entry.py |
| tests/r6/e46/test_e46.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e46/test_e46_entry.py; still runs the dry-run test research.r6_e46_dry_run (not converted) |
| tests/r6/e65/test_e65.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e65/test_e65_entry.py; still runs the dry-run test research.r6_e65_dry_run (not converted) |
