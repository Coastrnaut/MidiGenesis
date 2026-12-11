# CLI contract: `mg_repo_check retirement` (MG-1087)

```
mg_repo_check retirement [--root DIR] [--files LIST] --tests FILE [--table REL] [--dispositions REL]
mg_repo_check retirement --self-test
```

Defect lines (exit 1, then `retirement: FAILED (<n> problems)`):
`BAD <where>: <field>`, `STILL-REGISTERED <test>`, `STALE-DISPOSITION <test>`, `UNGUARDED <test>: <why>`,
`MISSING-TARGET <to>`, `STALE-REFERENCE <file>: <name>`.
Success (exit 0): `retirement: OK (<r> retired, <l> relabelled, <a> historical paths absent)`.
Input errors (exit 2): `error: <why>` (unreadable/non-json-v1 list, list without governance tests, unreadable table).

## CMake helper `tests/r6/process/retired_names.cmake`
`mg_retired_names(<table> <out_var>)`: list of retired `test` and relabel `from` names; FATAL_ERROR on a missing file,
wrong schema or non-array lists. TL-009 removes these names from its missing list.
