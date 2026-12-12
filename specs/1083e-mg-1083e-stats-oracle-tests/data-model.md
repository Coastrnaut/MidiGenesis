# Data model: MG-1083e

## Coverage row (tests/governance/r8/stats_oracle_coverage.tsv)
Comment lines `#`, then header `function	tests	parity	note`.
- function: a top-level def of scripts/experiments/stats.py; unique (coverage-duplicate).
- tests: `;`-separated basenames of the slice-e test files that call it (must equal the computed set: coverage-tests).
- parity: a method name present in tests/oracles/stats_methods/parity/cases.json (`"method": "<name>"`) or `-`
  (coverage-method).
- note: free text.
Rules: every called function has a row (coverage-unknown); every row's function is called (coverage-stale).

## Disposition row (evidence/disposition.md)
file, line, assertion (shortened), subject (stats.py | pipeline: <module> | reference | other), route (kept-T4 |
retires-with-MG-1084 | converted).
