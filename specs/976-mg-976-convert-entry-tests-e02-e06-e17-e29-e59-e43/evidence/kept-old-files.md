# MG-976 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e02/test_e02.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e02/test_e02_entry.py |
| tests/r6/e06/test_e06.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e17/test_e17.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e17/test_e17_entry.py |
| tests/r6/e29/test_e29.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e29/test_e29_entry.py |
| tests/r6/e59/test_e59.py | removed already (main) |
| tests/r6/e43/test_e43.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e43/test_e43_entry.py; still runs the dry-run test research.r6_e43_dry_run (not converted) |
