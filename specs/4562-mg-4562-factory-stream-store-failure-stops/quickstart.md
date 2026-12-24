# Quickstart: check MG-4562 (offline)

1. `ctest --preset windows-msvc-release -R "^(core\.factory_run|cli\.factory_unsaved_two_jobs)$"`.
2. Expected: two jobs, cell 1's stream blocked, a 5 s after-send read: 2 sends, cell 3 never started, exit 5, the event before the end of the read.
3. Without the blocking folder: 4 sends.
