# Data Model: Rename round fixture folders

## Fixture folder row (research.md R1)

| Field | Meaning |
|---|---|
| old entry | path under `tests/fixtures/` before the change |
| files | tracked file count |
| class | `pinned` or `move` |
| reason | pin source, or `no pin` |
| new name | purpose path, or `stays` |

Rule: a folder with any pinned file is `pinned` as a whole.

## Path map row (shared `docs/lab/history-words/engineering-path-map.tsv`)

Columns `old_path`, `new_path`, `feature` (tab-separated, `MG-1187`). One row per moved entry and one per moved file.
Append-only: rows are never edited or removed; an old path appears once; a new path appears once.

## Evidence files (`evidence/` in this spec folder)

`ctest-before.txt`, `ctest-after.txt` (sorted test names), `hashes-before.tsv`, `hashes-after.tsv` (path and blob
hash), `summary-before.txt`, `summary-after.txt` (inventory `--summary`), `content-matches.txt` (round words left inside moved
fixture content, spec FR-009).
