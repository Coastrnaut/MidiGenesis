# Data model: MG-3459

## pages.tsv (page table)

Comment lines start with `#`. Columns: `path`, `feature`, `action`, `where_or_why`, `sha256`, `git_blob`.

| action | meaning | where_or_why |
|---|---|---|
| retire | the note is gone | source numbers in the register, the feature folder, and "+ results page" when a passage moved |
| merge | the page is a section of the results page | results page |
| pack | the schema is a member of the schema file | schema file |
| keep | the page stays | who names it, or the other reason |

`sha256` and `git_blob` are those of the file at the base commit; a kept page has `-`. Rows are sorted by path.

## waves/W2.tsv, row kind `retired`

Columns as in the other wave tables: old path, `-`, `retired`, where the content is, sha256 of the old bytes, `-`.

Rules: old path absent from the tree; no file of the search area names it; the place and the hash are required.

## record-schemas.json

Object: file name of the old schema to the schema itself. Names begin with `evidence-` and end with `.schema.json`, strictly
ascending. At least one member.
