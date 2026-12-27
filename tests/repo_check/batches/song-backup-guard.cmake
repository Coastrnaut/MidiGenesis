# MG-1836: a worktree cleanup removes the folder only when every song of every experiment song index under it is in the
# backup with the listed SHA-256 (tools/repo_check/checks/song_backup_guard.cpp, cmake/worktree_cleanup.cmake).
# The end-to-end test builds a temporary git repository with worktrees under the build tree and removes it at the end.
add_test(NAME repo_check.cleanup_requires_song_backup
    COMMAND ${CMAKE_COMMAND} "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/song_backup_work" "-DGIT=${GIT_EXECUTABLE}"
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/song_backup/song_backup.cmake")
set_tests_properties(repo_check.cleanup_requires_song_backup PROPERTIES
    PASS_REGULAR_EXPRESSION "cleanup_requires_song_backup: OK" RUN_SERIAL TRUE TIMEOUT 300)
# MG-4730: the same for songs that no index lists, for closed names, links and the check-only mode.
add_test(NAME repo_check.cleanup_unindexed_songs
    COMMAND ${CMAKE_COMMAND} "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/unindexed_songs_work" "-DGIT=${GIT_EXECUTABLE}"
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/song_backup/unindexed_songs.cmake")
set_tests_properties(repo_check.cleanup_unindexed_songs PROPERTIES
    PASS_REGULAR_EXPRESSION "cleanup_unindexed_songs: OK" RUN_SERIAL TRUE TIMEOUT 600)
# MG-4730: no new line under cmake/, tools/ or scripts/ removes a worktree without that check.
mg_add_repo_check(NAME governance.worktree_removal_guarded CHECK worktree-removal-guarded
    PASS_REGULAR_EXPRESSION "worktree removal guarded: OK")
mg_add_repo_check(NAME governance.worktree_removal_guarded_selftest CHECK worktree-removal-guarded ARGS --self-test
    PASS_REGULAR_EXPRESSION "worktree-removal-guarded self-test: OK")
mg_add_repo_check(NAME governance.song_backup_guard_selftest CHECK song-backup-guard ARGS --self-test
    PASS_REGULAR_EXPRESSION "song-backup-guard self-test: OK")
