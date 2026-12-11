# Quickstart: validating MG-1186

1. Before the move: `ctest --preset windows-msvc-release -N > before.txt` (configured Release build).
2. After the move and a re-configure: `ctest --preset windows-msvc-release -N > after.txt`; the sorted test-name lines
   are identical and the "Total Tests" counts are equal.
3. `git ls-files tests/*.cmake | grep -i -F -e round -e r6_` prints nothing (no top-level round test file).
4. Each of the 22 old paths appears once in docs/lab/history-words/engineering-path-map.tsv and its new path is tracked.
5. `mg_ledger validate` and `mg_ledger registration-unchanged --base origin/main` give the same result as before;
   `ctest -R "^governance\.no_round_wording$"` passes with the lowered `tests` ratchet.
