# Contract: `mg_repo_check research-records --part registers`

`mg_repo_check research-records --part registers [--literature-dir <folder>] [--matrix <file>] [--known <file>]
[--print-counts] [--root <dir>]`

Rule names: `missing-field`, `key-form`, `two-keys`, `contrary-twice`, `review-status`, `answer-code`,
`screening-reversal`, `directness`, `internal-evidence`.

Known numbers, `tests/repo_check/research_registers_known.tsv`: lines `rule<TAB>claim<TAB>number`, sorted; `claim` is
`C01`..`C20`, or `all` for `two-keys`; `#` starts a comment line. `missing-field` is not allowed (exit 2).

Pass, exit 0:

```text
note: key-form C01: 3 found, 4 known; lower the number in tests/repo_check/research_registers_known.tsv
research registers: OK, 20 claim records, 1208 screening rows; known old breaks: key-form 88, two-keys 20, ...
```

Failure, exit 1: one line `DEFECT <rule> <claim>: <n> found, <m> known`, then each row, indented:
`C07-R3 contrary doi:10.1145/... (2 times)`, `C01-R1 link 3 arxiv:...: missing locator`,
`screening-C04.csv row 17: no decision`.

Exit 2: a file is missing or unreadable, or the table has a bad line. Without the default table no break is known; a table
named with `--known` must exist. Screening rows are counted with the header as row 1. `--print-counts` prints the current counts in the
table's form and exits 0; a person copies them, the tool never writes the table.
