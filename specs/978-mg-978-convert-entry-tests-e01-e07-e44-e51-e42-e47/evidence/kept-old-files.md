# MG-978 old test files (kept or deleted)

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. T032 deletes, in the commit of the mutation proof (evidence/mutation.log), every old file no equivalence harness imports. None of the six is imported (the e01, e07 and e44 harnesses load only the oracle exports through tests/r6/runner/entry_m3.py), so all six are deleted; the proof read them from the parent of that commit. OLD_HARNESS in tests/r6/experiments.cmake stays as provenance, as for E59, and the stale names in the corpus_single_reader allow-list match no file.

| old file | status |
|---|---|
| tests/r6/e01/test_e01.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e07/test_e07.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e44/test_e44.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e51/test_e51.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e42/test_e42.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e47/test_e47.py | deleted with the mutation proof (T032): no equivalence harness imports it |
