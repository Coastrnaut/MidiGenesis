# Contract: mg_repo_check stats-entry-parity (MG-2799)

    mg_repo_check stats-entry-parity [--root DIR] [--self-test]

Record format: [data-model.md](../data-model.md).

Output, in order: one `DEFECT <file>:<line> <kind> ...` line per defect (kinds entry-record, entry-unknown, entry-stale,
entry-duplicate, retired-early); one `UNCOVERED <id>: <entries joined with ; or ->` line per validated id without a
parity case; then either
`stats entry parity: OK (<e> entries, <m> methods, <u> without a parity case, <o> oracle functions uncovered; every method covered: yes|no)`
(exit 0) or `stats entry parity: FAIL (<d> defects)` (exit 1). An unreadable input prints `ERROR cannot read <file>`
and exits 2. `--self-test` prints `stats-entry-parity self-test: OK (<n> cases)`.

CTest: `backlog.r8_526.ac01` (pass pattern `stats-entry-parity self-test: OK`), `backlog.r8_526.ac02` (pass pattern
`stats entry parity: OK`).
