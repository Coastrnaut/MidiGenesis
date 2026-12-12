# Quickstart: MG-1082 validation

Build `mg_repo_check` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^^(governance\.r8_python_census^|governance\.r7_thin_wrappers)" -j 8 --timeout 900`.
Expected: `python census: OK (...)`, `python-census self-test: OK`, `r7_thin_wrappers: OK (enforce, 0 sites)`.
By hand: `mg_repo_check python-census` prints the class counts; the Paper v1 report is
`evidence/paper-v1-comparison.md`.

## T013 results (2026-12-10)

- governance.r8_python_census 3.5-5.7 s (under 5 s when the machine is idle; 5.7 s under a concurrent gov run), self-test
  OK (24 cases after MG-1083); real tree OK (272 files: 0 native, 11 exception, 187 pending, 74 historical).
- governance.r7_thin_wrappers passed.
- `^(governance|docs)\.` (402 tests, build/r8b-gov1.log): 37 failed during a concurrent relink; rerun on the stable
  build: all non-known failures pass except two caused here and fixed in 35fca090c (batch-parity record
  tests/repo_check/parity/r8-g19.json; pin manifest class `input` for the five sha256 literals of
  mg965_reconciliation.tsv). The remaining failures are the lead's known list.
- SC-005: no commit of this group touches specs/965-*, docs/lab/paper, registration or deviation files (the
  deviation-log change in the range is main's 74acb434b, merged).

## Converge (2026-12-10)

Converged, 0 findings: FR-001..011, SC-001..006 and US1..US4 checked against python_census.cpp, the census,
reconciliation and retention files, evidence/paper-v1-comparison.md and the T013 runs (SC-006: 3.47 s in the last
idle-ish run, build/r8b-gov3.log). tasks.md unchanged. Open (not gaps of this spec): Paper v1 finding F1 (studio stats
paired does not report the rank-biserial r) goes to research.
