# MG-977 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. T030 deletes, in the commit of the mutation proof (evidence/mutation.log), every old file no equivalence harness imports; the others stay (T036). The proof reads the old files from the parent of that commit.

| old file | why it is kept |
|---|---|
| tests/r6/e63/test_e63.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e63/test_e63_entry.py (`import test_e63 as OLD`) |
| tests/r6/e57/test_e57.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e57/test_e57_entry.py (`import test_e57 as OLD`) |
| tests/r6/e52/test_e52.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e52/test_e52_entry.py (`import test_e52 as OLD`) |
| tests/r6/e31/test_e31.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e31/test_e31_entry.py (`import test_e31 as OLD`) |
| tests/r6/e03/test_e03.py | deleted with the mutation proof (T030): no equivalence harness imports it (tests/r6/e03/test_e03_entry.py loads only the oracle export through tests/r6/runner/entry_m3.py); OLD_HARNESS in tests/r6/experiments.cmake stays as provenance, as for E59 |
| tests/r6/e64/test_e64.py | deleted with the mutation proof (T030): no equivalence harness imports it (tests/r6/e64/test_e64_entry.py loads only the oracle export through tests/r6/runner/entry_m3.py); OLD_HARNESS in tests/r6/experiments.cmake stays as provenance, as for E59 |
