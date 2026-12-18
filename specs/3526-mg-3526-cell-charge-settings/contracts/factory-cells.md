# Contract: `factory cells` (MG-3526)

`factory cells --run DIR` : one JSON line per planned cell, cell order: {cell, title, attempt, old, bench}. Exit 0.
Errors: factory.run (no plan), factory.cell_unreadable (an attempt record that does not parse; names the cell).

`factory cells --check FILE` : reads such lines. Exit 0 with {lines, old, states:{done,stopped,refused,not_run}}.
Errors (exit 2): factory.cell_cut_line (last line without final newline, an unparseable line, or an empty file; names
the line), factory.cell_incomplete (a bench line missing a field or with a wrong type; names line and field).
Neither prints request, reply or system text.
