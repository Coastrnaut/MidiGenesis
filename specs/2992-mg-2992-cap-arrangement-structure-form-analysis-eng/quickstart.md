# Quickstart: MG-2992

Build `mg_core_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^backlog\.mg_2992\."

- `backlog.mg_2992.ac01_label_and_boundary`: three different sections, a repeated bar under two labels, a moved label, renamed labels, no sections, no notes.
- `backlog.mg_2992.ac01_false_report_refused`: four planted false reports.

By hand: `midigenesis_ws studio song sections --input song.mgproj --json`.
