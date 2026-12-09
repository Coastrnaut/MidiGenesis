# MG-979 old test files kept on disk

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. The
mutation proof ran on 2026-12-08 (evidence/mutation.log, `mutation run: OK entries=6 cases=66`); T032 deletes, with
that proof, every old file no equivalence harness imports. Here every one is imported, so all six stay
(amendments/004.md). OLD_HARNESS in tests/r6/experiments.cmake stays as provenance.

| old file | status |
|---|---|
| tests/r6/e48/test_e48.py | kept: imported by tests/evidence/entries/m4/equiv_m4.py `old_test(nn)` (research.r7_equiv_e48, _failing_verdict) |
| tests/r6/e49/test_e49.py | kept: imported by tests/evidence/entries/m4/equiv_m4.py `old_test(nn)` (research.r7_equiv_e49, _failing_verdict) |
| tests/r6/e39/test_e39.py | kept: imported by tests/r6/e39/test_e39_entry.py `OLDTEST` (research.r7_equiv_e39) |
| tests/r6/e50/test_e50.py | kept: imported by tests/r6/e50/test_e50_entry.py `OLDTEST` (research.r7_equiv_e50) |
| tests/r6/e56/test_e56.py | kept: imported by tests/r6/e56/test_e56_entry.py `OLDTEST` (research.r7_equiv_e56) |
| tests/r6/e58/test_e58.py | kept: imported by tests/r6/e58/test_e58_entry.py `OLDTEST` (research.r7_equiv_e58) |
