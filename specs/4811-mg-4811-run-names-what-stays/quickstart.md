# Quickstart: A script run says what stays

Build target: `mg_core_tests`. Tests: `ctest --preset agent-ninja-release -R "^(backlog\.mg_4811\.|core\.r6_studio_script_)"`.

| Scenario | Test |
|---|---|
| All texts of a failed transcript write and of a refused line | `backlog.mg_4811.names_what_stays` |
| Folder, read-only file, open file, normal file with `--overwrite` | `backlog.mg_4811.place_tried_first` |

## Planted faults

| Fault | Expected red |
|---|---|
| The run returns the writer's own error, as before | names_what_stays |
| No line counts as changing | names_what_stays |
| The copy is asked about only when a branch other than the draft changed | names_what_stays (S8) |
| The versions are compared with those at the start of the run | names_what_stays (S9) |
| The check before the first line doesn't try to replace | place_tried_first |
