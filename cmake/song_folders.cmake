# What the checks before a removal need to know about song files (MG-4730). One place for cmake/worktree_cleanup.cmake
# and cmake/idle_builds.cmake; the endings are also in tools/repo_check/checks/song_backup_guard.cpp (kSongEndings).
# Contract: specs/4730-mg-4730-unindexed-songs-block-worktree-removal/contracts/guard.md.

# Endings of song files, compared without letter case.
set(MG_SONG_ENDINGS mid midi mgl mgchart mgproj mgarchive)

# Folders into which the tests write, directly in a build tree (build/<name> with a CMakeCache.txt of the same work folder).
# Songs in them are test songs: running the tests writes them again. Everything else in a build tree is checked, because
# people have put songs there by hand. A folder belongs here only when nothing but tests writes into it.
set(MG_TEST_OUTPUT_FOLDERS
    Testing artifacts cli-artifacts cli_generate_seed_determinism evidence ledger_cpp oracles r6-recorded
    r8_baseline_repeatable r8_musical_baseline repo_check test-temp tests x1_census x1_census_negative x8_census)
