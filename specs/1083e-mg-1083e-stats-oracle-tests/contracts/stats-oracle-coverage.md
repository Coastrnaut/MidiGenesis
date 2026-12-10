# Contract: mg_repo_check stats-oracle-coverage

    mg_repo_check stats-oracle-coverage [--root DIR] [--self-test]

Inputs (committed): scripts/experiments/stats.py, tests/r6/stats/test_*.py (the eight slice-e files), the coverage TSV,
tests/oracles/stats_methods/parity/cases.json.
Output: `DEFECT <kind> <subject>: <detail>` lines, then
`stats oracle coverage: OK (<n> functions: <c> covered, <u> not covered; every method covered: yes|no)` exit 0, or
`stats oracle coverage: FAIL (<d> defects)` exit 1; exit 2 when an input cannot be read.
Defect kinds: coverage-unknown, coverage-stale, coverage-method, coverage-duplicate, coverage-tests.
Self-test: `stats-oracle-coverage self-test: OK` when every planted case gives its defect and the clean tree passes.
CTest: governance.r8_stats_oracle_coverage (pass `stats oracle coverage: OK`),
governance.r8_stats_oracle_coverage_selftest (pass `stats-oracle-coverage self-test: OK`).
