# Quickstart: MG-867 (R6-291)

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.r6_retired_checks_recorded|governance\.round6_migration|governance\.r6_repo_check_batch_parity)"   # Total Tests: 3
ctest --preset windows-msvc-release -R "^(governance\.r6_retired_checks_recorded|governance\.round6_migration|governance\.r6_repo_check_batch_parity)"
git grep -n -E "round[345]_migration|benchmark_audit|evidence_map|research_backlog|final_reconcile" -- ':!docs/lab' ':!specs' ':!.autonomy'   # no output
```

Expected: `round6 migration: OK (amended)`, `round6 migration selftest: all N cases passed`,
`retired checks: 17 records, 7 scripts, 0 defects`, `batch parity: OK`.
