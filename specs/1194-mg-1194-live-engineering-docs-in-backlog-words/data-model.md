# Data Model: Live engineering docs in backlog words

## Kept line (`evidence/kept-lines.tsv`)

Columns `path`, `line`, `reason` (`quoted`, `dated-entry`, `allocation-record`, `dated-path`, `branch-name`,
`ledger-key`, `test-name`, `command-name`, `plan-id`, `generated`, `other-meaning`), `owner` (`MG-1165`, `MG-1191`,
`MG-1195` or `-`).

## Area file (`evidence/area.tsv`)

Columns `path`, `group` (`public`, `living`, `runbook`), `before`, `after` (live-line counts).

## Untouched file (`evidence/untouched.tsv`)

Columns `path`, `blob_before`, `blob_after`. Rule: equal.
