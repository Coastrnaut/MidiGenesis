# MG-981 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e10/test_e10.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e60/test_e60.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e60/test_e60_entry.py |
| tests/r6/e14/test_e14.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e14/test_e14_entry.py |
| tests/r6/e15/test_e15.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e15/test_e15_entry.py |
| tests/r6/e26/test_e26.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e26/test_e26_entry.py |
