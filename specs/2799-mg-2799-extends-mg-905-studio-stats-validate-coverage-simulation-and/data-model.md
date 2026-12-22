# Data Model: MG-2799

## Entry parity row (tests/governance/repo_structure/stats_entry_parity.tsv)

| Field | Rule |
|---|---|
| entry | `E` + the digits of the file stem `e<digits>.cpp`; unique (else `entry-duplicate`) |
| methods | validated ids the entry source names as a quoted string, sorted, joined with `;`; never empty |
| uncovered | the methods without a parity case, sorted, joined with `;`; `-` when none |

Lines starting with `#` and blank lines are ignored; the first other line is the header `entry	methods	uncovered`.
Validation: a row whose methods or uncovered differ from the computed values is `entry-record`; an entry that names a
method with no row is `entry-unknown`; a row whose entry names none (or has no file) is `entry-stale`; a row with fewer
than three cells is `entry-record`.

## Retirement state

`every method covered` = no validated id lacks a parity case, no oracle row has parity `-`, no entry names an
uncovered id. stats.py absent while not covered -> `retired-early`.
