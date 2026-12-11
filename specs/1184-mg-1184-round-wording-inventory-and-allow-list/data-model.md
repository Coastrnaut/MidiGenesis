# Data model: MG-1184

## InventoryRow

area, path, line (0 for a path row), kind (`test-name`, `label`, `folder`, `file-name`, `identifier`, `cmake`,
`preset`, `script`, `workflow`, `doc`, `data`), term, class (`kept`, `other-meaning`, `live`), reason (`-` when live).
Sorted by path, line, term.

## AllowListRow (engineering-allow-list.tsv and research-allow-list.tsv)

`kind` in `file`, `folder` (value ends in `/`), `name` (value must be the last path part of a `file` or `folder` row in
the same file); `value` non-empty; `reason` from the published list of spec FR-005 (`literature-review-round`,
`dated-record`, `registration`, `kept-name`, `frozen-name`, `hash-pinned`, `hash-pin`, `gated-spec-path`, `gated-spec`,
`this-inventory`, `parked`, `dated-block`, `frozen-record`, `check-name`). Lines starting with `#` and the header line are skipped.
Errors (exit 2): empty value, empty or unknown reason, unknown kind, duplicate (kind, value), `name` row without a
matching path row.

## Term files

`research-terms.txt` (whole words), `engineering-joined-terms.txt` (`r5_`, `r6_`, `r7_`, `r8_`, `round_`, `rounds_`,
`round3_`..`round8_`, `r8f`), `engineering-other-meanings.txt` (one phrase per line, for example `round(`,
`round trip`, `round-trip`, `round-robin`, `round robin`, `round number`, `round up`, `round down`, `rounds to`).

## Baseline file (`--write-baseline`)

`area\tlive_lines\tlive_files\tlive_paths` per area, then `total`, with a `# commit <sha>` first line.
