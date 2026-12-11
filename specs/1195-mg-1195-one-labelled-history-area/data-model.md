# Data Model: One labelled history area

## Move row (`evidence/move-table.tsv`)

Columns `old_path`, `decision` (`move`, `stay`), `new_path` (or `-`), `reason` (`registration`, `hash-pinned`, `-`),
`blob`. Rule: every tracked file under `rounds/` has exactly one row; a `move` row's blob equals the blob at
`new_path` after the move.

## Reader row (`evidence/readers.tsv`, `evidence/research-readers.tsv`)

Columns `reader_path`, `line`, `old_path`, `new_path`, `kind` (`code`, `test`, `script`, `build`, `living-doc`,
`frozen-citation`). Rule: no `frozen-citation` row is edited.

## Path-map row (`docs/lab/history-words/engineering-path-map.tsv`)

Columns `old_path`, `new_path`, `feature` (`MG-1195`). Append-only.
