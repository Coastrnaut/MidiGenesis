# Records (MG-1186)

- `ctest -N`: 2342 tests before and after; the sorted name lists are identical (ctest-before.txt, ctest-after.txt).
- `mg_ledger validate`: ledger valid.
- `mg_ledger registration-unchanged --base origin/round8/specs`: OK, 25 files byte-identical.
- docs/lab/history-words/engineering-path-map.tsv: 22 rows `old_path new_path MG-1186`, each old path once.
- Ratchet lowered with `--lower-ratchet`: tests 293 -> 227 lines, 22 -> 0 paths; tests/governance 2422 -> 2420;
  tests/repo_check 714 -> 712 (summary-before.txt, summary-after.txt).
- Only comment lines changed inside the renamed files (round markers and plan ids such as `(R6-007)` dropped, MG ids
  kept); test names, labels and commands are byte-identical.
