# MG-976 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. T030 deletes, in the commit of the mutation proof (evidence/mutation.log), every old file no equivalence harness imports; the others stay (T036). The proof read the old files from the parent of that commit (E59 from its last revision, 1b2de14e7). OLD_HARNESS in the eNN.cmake fragments stays as provenance, as for E59, and the stale names in the corpus_single_reader allow-list match no file.

| old file | why it is kept |
|---|---|
| tests/r6/e02/test_e02.py | deleted with the mutation proof (T030): no equivalence harness imports it (tests/r6/e02/test_e02_entry.py loads only the oracle export) |
| tests/r6/e06/test_e06.py | deleted with the mutation proof (T030): no equivalence harness imports it |
| tests/r6/e17/test_e17.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e17/test_e17_entry.py |
| tests/r6/e29/test_e29.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e29/test_e29_entry.py |
| tests/r6/e59/test_e59.py | removed already (main) |
| tests/r6/e43/test_e43.py | named as OLD_HARNESS of the converted registration (mutation driver old side, residual-python census); imported by the equivalence harness tests/r6/e43/test_e43_entry.py; (`import test_e43 as OLD`); the dry run is converted (research.r6_e43_dry_run, test_e43_dry_run.cpp) |
