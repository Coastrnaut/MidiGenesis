# Research: round wording inventory (MG-1184)

## R1. Shared folder layout (research/paper d797758c1)

- **Finding**: the folder holds `README.md`, `research-terms.txt` (27 whole words) and `research-allow-list.tsv`
  (`kind value reason`, header comment with the walk commit). The README lists research's reasons
  (`literature-review-round`, `dated-record`, `registration`, `kept-name`, `hash-pinned`, `gated-spec-path`, `parked`)
  and the engineering reasons accepted on 2026-12-10 (`dated-block`, `frozen-record`, `check-name`).
- **Decision**: engineering's files are `engineering-joined-terms.txt`, `engineering-other-meanings.txt` and
  `engineering-allow-list.tsv`; the allow-list in force is the union of both allow-list files; engineering never edits
  `research-*` files. The spec's earlier names (`allow-list.tsv`, `terms.txt`, `joined-terms.txt`,
  `other-meanings.txt`) are replaced by these.
- **Reason spellings**: research-allow-list.tsv uses `gated-spec`, `hash-pin`, `frozen-name` and `this-inventory`,
  while the README writes `gated-spec-path`, `hash-pinned` and `kept-name`. The reader accepts the union of both
  spellings (spec FR-005); engineering's own rows use research's file spellings (`gated-spec`, `this-inventory`) and
  the accepted engineering reasons.

## R2. Matching without regex

- **Decision**: lowercase each line once (ASCII), then for each word search with `std::string::find` and test the
  neighbouring characters: whole words need non-[letter, digit, underscore] on both sides; joined prefixes need a
  non-[letter, digit] before. Path matches use the same rules on the path string. Other-meaning phrases are plain
  strings; a match inside the span of a listed phrase on the same line is `other-meaning`.

## R3. Registration paths

- **Decision**: new read-only `mg_ledger registration-paths` prints `registrationPaths(repo, "HEAD")` one per line;
  `round-wording --ledger-tool PATH` runs it. CTest passes `$<TARGET_FILE:mg_ledger>`. No copy of the list exists.

## R4. Areas and kinds

- **Decision**: area as FR-003; kind from the path and line (rules in data-model.md), with `doc` for `.md`, `data` for
  `.json/.tsv/.csv/.txt`, `cmake` for `.cmake`/`CMakeLists.txt`, `preset` for `CMakePresets.json`, `workflow` for
  `.github/workflows/*`, `script` for `.py/.ps1/.sh`, `identifier` for source files, `test-name`/`label` when the line
  is an `add_test(NAME` or `LABELS` line, `folder`/`file-name` for path rows.

## R5. Holdout and binaries

- **Decision**: any tracked path containing the holdout folder name is dropped before reading (none is tracked); a file
  with a NUL byte in its first 8,000 bytes is skipped (as `git grep -I`).
