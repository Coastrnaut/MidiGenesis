# Contract: `mg_repo_check research-records --part registers`

`mg_repo_check research-records --part registers [--literature-dir <folder>] [--matrix <file>] [--known <file>]
[--print-known] [--root <dir>]`

Rule names: `missing-field`, `key-form`, `two-keys`, `contrary-twice`, `review-status`, `answer-code`,
`screening-reversal`, `directness`, `internal-evidence`.

Known breaks, `tests/repo_check/research_registers_known.tsv`: lines `rule<TAB>claim<TAB>row name`; `claim` is
`C01`..`C20`, or `all` for `two-keys`; `#` starts a comment line. `missing-field` is not allowed (exit 2). The same line
may stand there twice when the same work is listed twice.

Pass, exit 0:

```text
research registers: OK, 20 claim records, 1208 screening rows; known old breaks: key-form 88, two-keys 20, ...
```

Failure, exit 1, one line per broken row that is not in the table, `DEFECT <rule> <claim>: <row name>: <reason>`:

```text
DEFECT contrary-twice C07: C07-R3 contrary doi:10.1145/... (2 times): listed more than once
DEFECT missing-field C01: C01-R1 link arxiv:...: missing locator
DEFECT missing-field C04: screening-C04.csv row 17: no decision
DEFECT screening-reversal C04: screening-C04.csv row 30: no earlier row "doi:10.1/b title exclude" with another decision
```

and one line per table line whose row is fine now:
`DEFECT <rule> <claim>: <row name>: no longer broken; remove its line from tests/repo_check/research_registers_known.tsv`.

Exit 2: a file is missing or unreadable, the folder cannot be listed, the table has a bad line, or a file holds nothing
to check (`C01.json: no reason with links`, `screening-C01.csv: no column decision`,
`screening-C01.csv: no rows below the header`). Without the default table no break is known; a table
named with `--known` must exist. Screening rows are counted with the header as row 1. `--print-known` prints today's breaks in the
table's form and exits 0; a person copies them, the tool never writes the table.
