# Quickstart: MG-3048

Build `mg_core_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^backlog\.mg_3048\."

- `backlog.mg_3048.ac01_phrase_lineage`: steps, authors, references, none declared, usage errors.
- `backlog.mg_3048.ac01_lineage_in_export`: the exported file equals the command's record; the export without the option is unchanged.
- `backlog.mg_3048.ac02_history_closed`: undo, restore and merge are walked; the number of versions does not change; a version that cannot be read makes the history open.
- `backlog.mg_3048.ac02_false_lineage_refused`: five planted false records.
