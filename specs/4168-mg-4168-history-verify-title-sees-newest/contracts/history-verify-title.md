# Contract: `mg_evidence history verify --store DIR --title T` and `history prov --store DIR --title T [--out FILE]`

- Exit 0 and outcome `verified` only when every row is intact; the rows are the records of title T and every revision
  `pointers/T.json` (revision, prior) and `trusted/T.json` (revision) name, sorted by id.
- Exit 5, outcome `failed`, when any row is broken. Problem codes added by this feature:
  - `anchor_missing`: a named revision has no record; detail "named by <file> <field>".
  - `anchor`: a named revision's record is broken (its own problems come first); detail "named by <file> <field>".
  - `title_mismatch`: a named revision's record holds another title; detail "holds title <X>; named by <file> <field>".
  - `anchor_unreadable`: the row id is the title file's store-relative path; the file is not a JSON object.
- `history prov` exits 5 with `evidence.validation.history` in the same cases and writes no `--out` file.
- An unsafe title exits 2 with `evidence.usage.argument`, nothing read.
- Without `--title`: unchanged.
