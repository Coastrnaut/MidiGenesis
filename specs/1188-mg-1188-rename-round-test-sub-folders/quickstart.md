# Quickstart: validating MG-1188

1. Before: `ctest --preset windows-msvc-release -N` saved; `mg_repo_check round-wording --summary` saved.
2. After the move and a re-configure: equal totals and identical sorted test names.
3. `git ls-files tests/governance/r6 tests/governance/r7 tests/governance/r8 tests/ledger_cpp/r8 tests/journeys/r6`
   prints nothing.
4. The number of MG-1188 rows in engineering-path-map.tsv equals the number of files moved; every new path is tracked.
5. `mg_ledger validate` and `mg_ledger registration-unchanged --base origin/main` unchanged; the moved suites and
   `^governance\.no_round_wording` pass.
