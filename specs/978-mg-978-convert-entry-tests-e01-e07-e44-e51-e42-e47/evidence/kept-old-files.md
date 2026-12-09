# MG-978 old test files (kept or deleted)

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. T032 deletes, in the commit of the mutation proof (evidence/mutation.log), every old file no equivalence harness imports. The e01, e07 and e44 harnesses load only the oracle exports (tests/r6/runner/entry_m3.py), so those three are deleted; the proof read them from the parent of that commit. E42, E47 and E51 are imported by the M4 equivalence harness (tests/evidence/entries/m4/equiv_m4.py `old_test(nn)`, research.r7_equiv_e42/e47/e51), so they stay (T036); they were deleted in 5717bf0f6 and restored after the targeted test run showed those harnesses failing. OLD_HARNESS in tests/r6/experiments.cmake stays as provenance, as for E59, and the stale names in the corpus_single_reader allow-list match no file.

| old file | status |
|---|---|
| tests/r6/e01/test_e01.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e07/test_e07.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e44/test_e44.py | deleted with the mutation proof (T032): no equivalence harness imports it |
| tests/r6/e51/test_e51.py | kept (T036): imported by tests/evidence/entries/m4/equiv_m4.py `old_test(nn)` (research.r7_equiv_e51) |
| tests/r6/e42/test_e42.py | kept (T036): imported by tests/evidence/entries/m4/equiv_m4.py `old_test(nn)` (research.r7_equiv_e42) |
| tests/r6/e47/test_e47.py | kept (T036): imported by tests/evidence/entries/m4/equiv_m4.py `old_test(nn)` (research.r7_equiv_e47) |
