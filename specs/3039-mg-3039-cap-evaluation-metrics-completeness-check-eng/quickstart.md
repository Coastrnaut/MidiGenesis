# Quickstart: MG-3039

Build `mg_core_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^backlog\.mg_3039\."

- `backlog.mg_3039.ac01_every_planned_place`: a complete song, each of the four gaps, a planned rest, a song without a plan, through the command.
- `backlog.mg_3039.ac01_false_report_refused`: five planted false reports.

By hand: `midigenesis_ws studio song completeness --input song.mgproj --json`.

## Fail-check (2026-12-21, on the branch merged with batch E)

- A gap reported as sounding: `ac01_every_planned_place` fails (the report's own check refuses the output with `studio.report.false`, exit 5); `ac01_false_report_refused` fails at "the true report is accepted".
- The report's check accepts everything: `ac01_false_report_refused` fails, all seven planted faults are accepted.

`studio.report.false` guards against a fault in the program itself, so no user input reaches it; the planted records and the first change above are its evidence.

Afterwards the code was restored, rebuilt and the tests passed again.
