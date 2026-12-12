# Data Model: tools/ledger and tools/evidence without rounds

## Alias row (`evidence/aliases.tsv`)

Columns `program`, `old`, `new`. Rows: `mg_ledger round plan-block`, `mg_ledger amend-round6 amend-block6`,
`mg_ledger --round --block` (extend option). Rule: for each row the old and new spellings give identical stdout,
stderr and exit code on the same input.

## Kept line (`evidence/kept-lines.tsv`)

Columns `path`, `line`, `reason` (`persisted`, `ledger-key`, `test-name`, `dated-path`, `other-meaning`, `plan-id`),
`owner` (`MG-1165`, `MG-1195` or `-`).

## Bind comparison

One line per ledger feature id: id, then the plan file and the first line of the found row; before and after files
equal.
