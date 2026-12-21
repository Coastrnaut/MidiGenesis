# Quickstart (MG-1394)

```text
cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests
ctest --preset agent-ninja-release -R "^backlog\.cap_0104|restore_upgrade_copy|studio_backup|workspace_migration|workspace_restore"
```

Expected: all pass. The test unpacks the committed old archive in a temporary folder, opens it (upgrade), edits it, and
restores the copy; see [contracts/restore-upgrade-copy.md](contracts/restore-upgrade-copy.md).

## Fail checks (2026-12-21)

- Restore step skipped (`restoreCopyAsNewWorkspace` returns after the checks without making the folder):
  `restoresTheSongFromBeforeTheUpgrade` and `commandLineRestoresTheCopy` fail ("Compared lists have different sizes").
- List skipped (`chooseUpgradeCopy` returns at once): `restoresTheSongFromBeforeTheUpgrade` and
  `statusAndListOnlyWithCopies` fail.
- Clean tree: `test_restore_upgrade_copy` 6 passed, 0 failed.
