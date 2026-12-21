# Quickstart: MG-2992

Build `mg_core_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^backlog\.mg_2992\."

- `backlog.mg_2992.ac01_label_and_boundary`: three different sections, a repeated bar under two labels, a moved label, renamed labels, no sections, no notes.
- `backlog.mg_2992.ac01_false_report_refused`: four planted false reports.

By hand: `midigenesis_ws studio song sections --input song.mgproj --json`.

## Fail-check (2026-12-21, on the branch merged with batch E)

- The boundary copied from the planned bar instead of the notes: `ac01_label_and_boundary` fails (a label one bar late gets the wrong place, the report's own check refuses it with `studio.report.false`).
- The report's check accepts everything: `ac01_false_report_refused` fails, all eight planted faults are accepted.

`studio.report.false` guards against a fault in the program itself, so no user input reaches it; the planted records and the first change above are its evidence.

Afterwards the code was restored, rebuilt and the tests passed again.
