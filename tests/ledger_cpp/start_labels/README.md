# Planted roots for governance.mg_order_start_labels (MG-1143, CR-08)

What this is: planted repository roots for the start-label test of `mg_ledger backlog`.
How to run it: nothing to run here; the test `governance.mg_order_start_labels` runs each case (run with `ctest
--preset windows-msvc-release`).

Each folder is a `--root` for `mg_ledger backlog --recordable` with its own `.autonomy/ledger.json` and
`docs/lab/engineering/backlog/start-labels.tsv`. `args.txt` holds extra arguments (one line, split on spaces).
On exit 0 stdout must equal `expected.txt` byte for byte (and be equal on a second run); on exit 1 stdout must be empty
and stderr must contain the line in `expected-stderr.txt`. The driver `../start_labels.cmake` reads the table below.

| case | exit | what it shows |
|---|---|---|
| closed-x06 | 0 | a graph-closed X06 id is held while only `PRE` is open (story 1) |
| closed-t6 | 0 | a graph-closed T6 id is held (story 1) |
| closed-pre | 0 | a graph-closed `PRE` id is offered; a row for a passed id is ignored |
| pre-graph-open | 0 | a `PRE` id with an open predecessor or an enforced later-id edge is listed under graph open; CRLF and blank lines read |
| unknown-label | 1 | label `X6` refused naming the row (story 2) |
| duplicate-id | 1 | a second row for one id refused |
| unknown-id | 1 | a row for an id not in the ledger refused |
| unlabelled | 0 | an id with no row is held as `unlabelled` |
| empty-file | 1 | an empty file has no header |
| x06-opened | 0 | `--open-labels X06,PRE` offers the X06 id and still holds the T6 id; header in vocabulary order (story 3) |
| x06-opened-json | 0 | the same with `--json` |
| usage-bad-label | 2 | `--open-labels X6` is a usage error |
| usage-with-write | 2 | `--recordable` with `--write` is a usage error |
