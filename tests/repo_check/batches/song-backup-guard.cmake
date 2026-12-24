# MG-1836: a worktree cleanup removes the folder only when every song of every experiment song index under it is in the
# backup with the listed SHA-256 (tools/repo_check/checks/song_backup_guard.cpp, cmake/worktree_cleanup.cmake).
# The end-to-end test builds a temporary git repository with worktrees under the build tree and removes it at the end.
add_test(NAME repo_check.cleanup_requires_song_backup
    COMMAND ${CMAKE_COMMAND} "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/song_backup_work" "-DGIT=${GIT_EXECUTABLE}"
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/song_backup/song_backup.cmake")
set_tests_properties(repo_check.cleanup_requires_song_backup PROPERTIES
    PASS_REGULAR_EXPRESSION "cleanup_requires_song_backup: OK" RUN_SERIAL TRUE TIMEOUT 300)
mg_add_repo_check(NAME governance.song_backup_guard_selftest CHECK song-backup-guard ARGS --self-test
    PASS_REGULAR_EXPRESSION "song-backup-guard self-test: OK")
