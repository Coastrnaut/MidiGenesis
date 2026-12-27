# Quickstart: check MG-4562 (offline)

1. `ctest --preset windows-msvc-release -R "^(core\.factory_run|cli\.factory_unsaved_two_jobs)$"`.
2. Expected: two jobs, cell 1's stream blocked, a slow after-send read: exit 5, the event before the end of the read, no start after it. `core.factory_run` holds cell 2's send under way and counts exactly 2 sends, cell 3 never started. In `cli.factory_unsaved_two_jobs` cell 2 may not start at all (MG-5223).
3. Without the blocking folder: 4 sends.
