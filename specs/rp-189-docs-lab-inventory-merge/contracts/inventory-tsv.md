# Contract: inventory.tsv (RP-189, read by RP-233 and the RP-223/RP-194 waves)

- UTF-8, tab-separated, LF line ends, one header line starting `# ` naming the walk commit and the listing command,
  then the column header line, then one row per in-scope file sorted by path.
- Columns, in order: `path ext owner class protected_reason code_readers doc_readers code_reader_paths target action rule`.
- No tab or newline inside a field. Empty fields are empty strings.
- `path` values are exactly the D1 listing on the walk commit; RP-233 uses `class` and `protected_reason` as its file-level
  class without a second walk.
- Stability: later waves add new files only by a new walk with a new commit in the header; rows are never edited by hand.
