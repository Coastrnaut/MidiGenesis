# MG-978 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e01/test_e01.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e01/test_e01_entry.py |
| tests/r6/e07/test_e07.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e07/test_e07_entry.py |
| tests/r6/e44/test_e44.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e44/test_e44_entry.py |
| tests/r6/e51/test_e51.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e42/test_e42.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e47/test_e47.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
