# Quickstart: MG-3048

Build `mg_core_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^backlog\.mg_3048\."

- `backlog.mg_3048.ac01_phrase_lineage`: steps, authors, references, none declared, usage errors.
- `backlog.mg_3048.ac01_lineage_in_export`: the exported file equals the command's record; the export without the option is unchanged.
- `backlog.mg_3048.ac02_history_closed`: undo, restore and merge are walked; the number of versions does not change; a version that cannot be read makes the history open.
- `backlog.mg_3048.ac02_false_lineage_refused`: five planted false records.

## Fail-check (2026-12-21, on the branch merged with batch E)

- The first version and the shown one left out of the steps: `ac01_phrase_lineage` fails. `--phrase` ignored by the export: `ac01_lineage_in_export` fails (no file, not in the manifest).
- Only the first parent followed and a damaged version called closed: `ac02_history_closed` fails at the count of versions read (8 of 9), at the renumbered track and at the unreadable version.
- The record's check accepts everything: `ac02_false_lineage_refused` fails, the planted faults are accepted.

Afterwards the code was restored, rebuilt and the tests passed again.
