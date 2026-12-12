# Data Model: scripts/ without rounds

## Pin row (`evidence/pins.tsv`)

Columns `path`, `kind` (`hash-pinned`, `registration`, `persisted`), `found_in` (record path or `-`).

## Kept line (`evidence/kept-lines.tsv`)

Columns `path`, `line`, `reason` (`hash-pinned`, `registration`, `persisted`, `dated-path`, `test-name`,
`fixture-path`, `plan-id`, `other-meaning`), `owner` (`MG-1165`, `MG-1187`, `MG-1195` or `-`).

## Output capture (`evidence/outputs-before.tsv`, `evidence/outputs-after.tsv`)

Columns `test_or_script`, `output`, `sha256`. Rule: before equals after.

## Parsed-code row (`evidence/parsed-code.tsv`)

Columns `path`, `equal` (`yes`/`no`). Rule: every row `yes`.
