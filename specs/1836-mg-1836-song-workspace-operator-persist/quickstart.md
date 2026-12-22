# Quickstart: MG-1836

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_repo_check`.
2. `ctest --preset agent-ninja-release -R "^repo_check\.cleanup_requires_song_backup$|^governance\.song_backup_guard_selftest$" --timeout 900`.
3. Rerun `-R "^build\.song_index$|^governance\.repo_structure"` (index format and subcommand list).
