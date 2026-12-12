# Quickstart: check MG-1187

Run from the repository root of the implementation branch (no holdout path is searched).

1. Test list: compare `evidence/ctest-before.txt` and `evidence/ctest-after.txt`; they must be identical
   (`ctest --preset windows-msvc-release -N` gives the list; keep only the test name lines and sort them).
2. Content: for every moved file, its hash in `evidence/hashes-before.tsv` must equal the hash of its new path in
   `evidence/hashes-after.tsv` (the map gives the new path). For `tests/fixtures/r6/` both lists must be equal as is.
3. Wording: `mg_repo_check round-wording --summary` shows the `tests` area at the lowered ratchet values, and
   `ctest --preset windows-msvc-release -R governance.no_round_wording` passes.
4. Records: `mg_ledger validate` and `mg_ledger registration-unchanged --base <before commit>` both pass.
5. Readers: run the targeted tests of every area with a changed reader (cycle-time rule 2) and the
   `governance` and `docs` tests.

Expected: every step passes; the old round-named fixture paths outside `tests/fixtures/r6` no longer exist.
