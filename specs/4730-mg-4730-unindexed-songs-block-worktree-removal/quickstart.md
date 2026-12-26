# Quickstart: check MG-4730

```text
ctest --preset agent-ninja-release -R "song_backup|cleanup_unindexed|temporary_worktree_songs|idle_builds_songs|worktree_removal_guarded" -j 8
```

The tests make their own git repository in a temporary folder. They never use a real worktree or the real backup.
Planted faults: table in spec.md.
