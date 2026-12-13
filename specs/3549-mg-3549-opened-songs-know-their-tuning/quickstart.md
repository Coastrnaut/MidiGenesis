# Quickstart: MG-3549

`ctest --preset windows-msvc-release -R "core.opened_song|develop_idea_task_path"` in the final test run. By hand: File > Open with a song text whose bass plays C1; the status line names Drop C;
Edit > Tuning changes it.

By hand: A song text whose bass plays C1: the remark names Drop C. `studio edit tuning --tuning standard --input FILE --dry-run --json` answers with the new version.
