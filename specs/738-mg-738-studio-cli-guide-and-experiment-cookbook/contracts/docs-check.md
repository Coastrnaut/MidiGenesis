# Contract: r6_cli_docs_check (MG-738)

| mode | args | test | output |
|---|---|---|---|
| docs | <repo root> | governance.r6_cli_docs | `DOCS <kind> <detail>` per defect; `r6_cli_docs_check: OK docs commands=<n> codes=<n> recipes=<n>` |
| cookbook | <midigenesis_ws\|none> <repo root> <work> <transcript> | docs.r6_cli_cookbook_runs | `RECIPE <family> <line> -> exit <n>`; `r6_cli_docs_check: OK cookbook recipes=6 lines=<n>`; `skip: ...` first without midigenesis_ws |

Defect kinds: undocumented (command missing from the index), unknown (index or recipe names no such command),
error_code (row missing, extra or different exit), exit_table (code or key missing), recipe (family missing, extra or
duplicated, line without `# exit N`), provider (a provider other than mock or replay).

Recipe line grammar: `midigenesis_ws <arg> ... # exit <N> [<json.path>=<value> ...]`; `<json.path>` is dot-separated
keys from the envelope root (array indexes as numbers); `<value>` compares with the JSON value's text (strings
unquoted, numbers and booleans as printed).
