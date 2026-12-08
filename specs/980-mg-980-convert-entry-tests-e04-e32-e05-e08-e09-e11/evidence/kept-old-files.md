# MG-980 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e04/test_e04.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e04/test_e04_entry.py |
| tests/r6/e32/test_e32.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e32/test_e32_entry.py |
| tests/r6/e05/test_e05.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e08/test_e08.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e09/test_e09.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e11/test_e11.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
