# Data Model: MG-1004

## Disposition table (`tests/governance/dispositions.json`)

| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.r8.dispositions/1` |
| note | string | free text |
| rows | array | one object per registered `governance.*` test, sorted by test |

Row:

| Field | Type | Rule |
|-------|------|------|
| test | string | starts `governance.`; unique across rows |
| invariant | string | non-empty |
| consumers | array of string | non-empty; each `gate`, `ci`, `ledger-record`, or `preset:`/`label:`/`test:` + non-empty name |
| mutation_group | string | non-empty; `none` or a name |
| disposition | string | `keep`, `migrate-to-typed-data`, `retire-candidate`, `undecided` |
| reason | string | non-empty |

## Registered test list (CTest json-v1)

`kind` = `ctestInfo`, `version.major` = 1, `tests[].name`. Only names with prefix `governance.` count; duplicate names
count once; zero governance names is an input error.

## Runner log

Text. Case line: after an optional `-- `, starts `ok ` or `FAIL `. Attempt marker: `attempt <n>`. CTest result line:
`Test #<k>: <name> ... Passed|***Failed`. Last check: the last non-empty line.
