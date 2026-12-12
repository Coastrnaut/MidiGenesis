# Quickstart: MG-1083 slice A

Build mg_repo_check through the token; then
`ctest --preset agent-ninja-release -R "^^governance\.r8_python_census" -j 8 --timeout 900`.
Expected: `python census: OK (...)` with a `FAMILY_D` count line per kind, and `python-census self-test: OK`.

## Notes (implement, 2026-12-10)

- T001: starting tests recorded from `ctest --preset agent-ninja-release --show-only=json-v1` (scratch, not committed).
- Map: 138 rows: 22 active-check, 34 historical-parity, 80 helper (42 on the historical route), 2 oracle. Slices:
  MG-1083-B runner, C r7, D pipeline/process/release/holdout, E stats, F paper, H workspace oracles, I eNN/corpus
  helpers with no starting test (confirm caller; may retire with MG-1085). Ids are placeholders for the lead.
- Open item (US3, OD-R8-15): 34 historical-parity files started by the research.r7_equiv_* tests need audit
  DISPOSITION rows before their tier move; no tier or registration change here.
  Closed 2026-12-10 by research's ruling (rulings section 21, a7 item 5): the rows are in
  `tests/governance/r8/family_d_audit.tsv` (24 migrate, 8 keep-then-migrate, 2 keep), checked by the census (FR-007);
  expected output adds `AUDIT migrate 24`, `AUDIT keep-then-migrate 8`, `AUDIT keep 2`.
- Check: `python-census self-test: OK (24 cases)` (8 new planted: map-unknown, map-stale, map-kind, map-duplicate,
  map-slice, map-route, slice-unused, slice hours); real tree OK with FAMILY_D counts above.
- Targeted: governance.r8_python_census, _selftest, governance.r7_thin_wrappers: 3/3 passed.
- SC-004: `git diff 597bcf918 -- <family D files>` empty; no tests/*/CMakeLists.txt or tests/tiers.cmake change.

## Converge (2026-12-10)

Converged: FR-001..006, SC-001..004 and US1..US3 checked against python_census.cpp and the two data files; 0 findings.
The slice files of FR-003 are the map rows naming each slice (the slice plan holds area, tests, assertions, expected
source and hours; the data model keeps the file list in one place). tasks.md unchanged.

## Converge (2026-12-12, by reading only; no test or check program was run)

Requirements FR-001..007, SC-001..004 and US1..US3 checked again: 0 new findings, no task appended. T012 stays open
(run deferred to the final test run). Residual outside this spec: 100 census files still wait for MG-1083, and the
ledger acceptance (their conversion) is wider than this spec. See evidence/parity.md for what the parity records show.
