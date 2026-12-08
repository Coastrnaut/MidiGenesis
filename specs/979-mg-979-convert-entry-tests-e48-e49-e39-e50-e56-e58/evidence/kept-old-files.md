# MG-979 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. Deletion (the T030-class task) stays open until the lead's gate has run the old-side mutation comparison.

| old file | why it is kept |
|---|---|
| tests/r6/e48/test_e48.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e49/test_e49.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census) |
| tests/r6/e39/test_e39.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e39/test_e39_entry.py |
| tests/r6/e50/test_e50.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e50/test_e50_entry.py |
| tests/r6/e56/test_e56.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e56/test_e56_entry.py |
| tests/r6/e58/test_e58.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e58/test_e58_entry.py |
