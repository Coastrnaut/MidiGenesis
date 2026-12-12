# Data Model: No-Python policy (MG-1084)

## Exception entry (`tests/governance/r8/python_exceptions.tsv`)
Columns `pattern class approval active sha256`; class `spec-kit`, `daw-host`, `stats-oracle`, `theory-reference`, `citations`, `historical`, `parked`. `historical`
rows name one exact path and its sha256; `parked` rows have `active` = `no` and admit no file. Rules: an active entry
must admit at least one tracked file (else `stale-exception`); the set of classes and patterns is fixed by the spec
(else `unapproved-exception`).

## Retirement row (`tests/governance/r8/python_retirement.tsv`)
Columns `file line removed_text last_commit reason keeping_test`. Rule: reason non-empty; keeping_test is `-` or a
registered test name.

## Finding (check output)
`kind path_or_test`; kinds `python-file`, `python-test`, `unapproved-exception`, `stale-exception`,
`historical-changed`, `historical-active`, `census-mismatch`, `retirement-invalid`. Exit 0 with none, 1 with any, 2
when an input cannot be read.
