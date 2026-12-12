# Contract: `midigenesis recipes status`

```text
midigenesis recipes status [--table FILE] [--use-case ID] [--json]
```

Read only. Text output, one line per built-in recipe version and use case with an entry (or one `no decision` line
per built-in recipe when it has none), catalog order then use case:

```text
pop_first_sketch v1 use_case=pop_first_sketch status=promoted grade=technical roles=bass,lead label="technical checks only; not listening-validated"
rock_first_sketch v1 no decision
```

A stale entry prints `status=stale (was promoted: <reason>)`. `--json` prints `mg.recipe.status/1`
`{schema, entries:[{recipe, version, use_case, status, stored_status, grade, label, roles, reason}]}` with no score
member. Exit codes: 0, usage 2, I/O 3, parse 4, bad table 5 (`recipe.lifecycle.bad_table`).
