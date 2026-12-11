# Data Model: One labelled history area

## Move row (`evidence/move-table.tsv`)

Columns `old_path`, `decision` (`move`, `stay`), `new_path` (or `-`), `reason` (`registration`, `frozen-json`,
`hash-pinned`, `run-of-record`, `paper-pin`, `pinned-shell`, `-`), `blob`, `sha256`. Rule: every tracked file under `rounds/` has exactly one row; a `move` row's blob equals the blob at
`new_path` after the move.

## Reader row (`evidence/readers.tsv`, `evidence/research-readers.tsv`)

Columns `reader_path`, `line`, `old_path`, `new_path`, `kind` (`code`, `test`, `script`, `build`, `living-doc`,
`frozen-citation`). Rule: no `frozen-citation` row is edited.

## Path-map row (`docs/lab/history-words/engineering-history-map.tsv`)

Columns `old_path`, `new_path`, `sha256_before`, `sha256_after`, `feature` (`MG-1195`). Append-only. Rule:
`sha256_before` = `sha256_after` = sha256 of the file at `new_path` (research ruling §165 b). The shared
`engineering-path-map.tsv` (MG-1186) is read alongside it and gets no MG-1195 rows.

## Frozen-citation row (`evidence/frozen-citations.tsv`)

Columns `record_path`, `line`, `cited_path`, `resolved_path`, `stated_hash` (or `-`), `sha256`, `result` (`direct`,
`mapped`, `unresolved`, `hash-mismatch`). Rule: 0 `unresolved` and 0 `hash-mismatch` rows.
