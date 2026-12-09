# MG-980 old test files (kept or deleted)

FR-013 exception (spec divergence note, Session 2026-12-08): an old file stays while anything still reads it. The
mutation proof ran on 2026-12-08 (evidence/mutation.log, `mutation run: OK entries=6 cases=73`, commit 67b7c3a52);
T034 then deleted, one commit per entry, every old file no equivalence harness imports (amendments/001.md).
OLD_HARNESS in tests/r6/experiments.cmake, comments in the converted .cpp files, fixture MANIFEST.json "serves" notes
and tests/r6/end_user_paths/honesty-reasons.json stay as provenance, as for E01, E07, E44 and E59.

| old file | status |
|---|---|
| tests/r6/e04/test_e04.py | kept: imported by tests/r6/e04/test_e04_entry.py `OLDTEST` (research.r7_equiv_e04) |
| tests/r6/e32/test_e32.py | kept: imported by tests/r6/e32/test_e32_entry.py `OLDTEST` (research.r7_equiv_e32) |
| tests/r6/e05/test_e05.py | deleted in b797a146b (research.r7_equiv_e05, tests/r6/r7/equiv_m6.py, reads only the oracle export) |
| tests/r6/e08/test_e08.py | deleted in fd42931f5 (research.r7_equiv_e08, equiv_m6.py, oracle export only) |
| tests/r6/e09/test_e09.py | deleted in d80f2dfe7 (research.r7_equiv_e09, equiv_m6.py, oracle export only) |
| tests/r6/e11/test_e11.py | deleted in b4bb40397 (research.r7_equiv_e11, equiv_m6.py, oracle export only) |
