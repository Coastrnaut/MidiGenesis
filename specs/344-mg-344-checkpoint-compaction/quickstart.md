# Quickstart: MG-344 Checkpoint compaction

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "journal_maintenance|test_workspace_journal|workspace_sqlite|workspace_durability|studio_autosave|studio_checkpoint" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R journal_maintenance
```

Expected: `workspace_journal_maintenance_check: OK`; `test_workspace_journal` shows passive and truncate folds with no
readers, deferred with a reader holding a snapshot, an edit committed during maintenance, and equal history counts and
hashes before and after.
