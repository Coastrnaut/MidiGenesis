# Data Model: Plain identifiers in include/ and the Qt-free core

## Kept line (`evidence/kept-lines.tsv`)

Columns: `path`, `line`, `reason` (one of `persisted`, `test-name`, `dated-path`, `other-meaning`, `plan-id`),
`owner` (`MG-1165` for test names, `MG-1195` for dated paths, `-` otherwise). Sorted by path then line.

## Rename row

Not used: research R1 finds no identifier to rename. If one is found at implement, a row `old new kind files` is added
to `evidence/renames.tsv` and FR-010 applies (no alias).

## Other-meaning phrase

One plain phrase per line in `docs/lab/history-words/engineering-other-meanings.txt`: `pyRound6`, `round6(`.
