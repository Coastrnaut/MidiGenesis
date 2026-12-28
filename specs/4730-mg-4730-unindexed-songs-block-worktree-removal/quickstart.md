# Quickstart: check MG-4730

```text
ctest --preset agent-ninja-release -R "song_backup|cleanup_unindexed|temporary_worktree_songs|r6_agent_slot_builds|worktree_removal_guarded|r7_cleanroom" -j 8
```

The tests make their own git repository in a temporary folder. They never use a real worktree or the real backup.
`governance.r6_agent_slot_builds` is a plain CMake script and runs without a build. Planted faults: table in spec.md.
