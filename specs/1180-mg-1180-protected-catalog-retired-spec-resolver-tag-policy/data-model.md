# Data model: MG-1180

## Retirement row (`tools/ledger/data/retirement-catalog.tsv`)

| Field | Meaning | Rule |
|---|---|---|
| mg_id | original feature id | `MG-` and digits; key part 1 |
| file | file name inside the folder | key part 2; (mg_id, file) unique |
| revision | commit where the bytes are read | full 40-character id; must exist locally |
| old_path | path at that commit | starts with `specs/` |
| blob | blob id at revision:old_path | must equal the stored blob |
| sha256 | SHA-256 of the bytes | 64 lowercase hex characters |
| size | byte count | whole number |
| disposition | `retired` or `rolled-back` | exact words |
| successors | successor ids, comma separated, or `none` | not empty |
| readers | reader mapping (old reader to new path), or `none` | not empty |
| approvals | path and blob of the authorization record | not empty |
| rollback | commit that restores the folder | full commit id |

A `rolled-back` row is appended after the `retired` row it reverses; the earlier row stays.

## Protected row (`tools/ledger/data/protected-catalog.tsv`)

path, kind, blob, sha256, size, reason, feature. Kind `bytes`: the file must stay byte-identical (evidence named by
passed records, MG-769 freeze run records). Kind `present`: the path must exist and is never retired, moved or archived,
but may be edited in place (MG-1183 parked sources, registration paths); blob, sha256 and size are `-`. A path is
protected if it equals a row path or lies inside a row folder.

## Tag authorization row (`tools/ledger/data/tag-authorizations.tsv`)

tag (starts with `archive/`), commit, owner words verbatim, time (EST), session.

## Finding

code, feature id (if any), path, commit (if any), plain message. Codes: `ARCHIVE_COMMIT_MISSING`,
`ARCHIVE_PATH_MISSING`, `ARCHIVE_BYTES_DIFFER`, `CATALOG_EDITED`, `CATALOG_ROW_REMOVED`, `CATALOG_FIELD_MISSING`,
`CATALOG_DUPLICATE`, `CATALOG_PROTECTED`, `PROTECTED_CHANGED`, `PROTECTED_MISSING`, `TAG_UNAUTHORIZED`, `TAG_MOVED`.
