# MG-977 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e63/test_e63.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e63/test_e63_entry.py; still runs the dry-run test research.r6_e63_dry_run (not converted) |
| tests/r6/e57/test_e57.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e57/test_e57_entry.py |
| tests/r6/e52/test_e52.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e52/test_e52_entry.py |
| tests/r6/e31/test_e31.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e31/test_e31_entry.py |
| tests/r6/e03/test_e03.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e03/test_e03_entry.py |
| tests/r6/e64/test_e64.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e64/test_e64_entry.py |
