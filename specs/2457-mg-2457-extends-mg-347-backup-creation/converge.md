# Outside converge: MG-2457

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b; re-read on 8d6b3e0d23: every file:line above re-checked in this copy; results from join-r1-product.log)
- outcome converged (0 gaps)

A tests-only feature (FR-011): it proves existing MG-347/348/349 backup and restore code. Product chains used below:

- Backup "B": studio File > Back Up Now / Create Named Backup (src/gui/mainwindow.cpp:1018-1028) ->
  StudioDocument::backupNow (src/gui/document.cpp:1818-1820) -> BackupScheduler::backupNow
  (src/workspace/backup_schedule.cpp:327-333) -> createBackup (src/workspace/backup.cpp:350); and CLI
  `midigenesis_ws backup DIR [--label]` (src/cli_ws/ws_cli.cpp:2792 -> cmdBackup :873-882, Named when --label).
- Restore "R": studio File > Restore Backup as New Workspace (mainwindow.cpp:1030-1040 -> restoreBackup :3194-3195) and
  CLI `midigenesis_ws restore` (ws_cli.cpp:2793 -> cmdRestore :933-956) -> restoreCopyAsNewWorkspace
  (src/workspace/restore.cpp:273-277) -> restoreBackupAsNewWorkspace (:264) -> verifyBackupFolder (restore.cpp:154;
  backup.cpp:432).
- Listing "L": listBackups (backup.cpp:466) from the scheduler's refresh and rotation (backup_schedule.cpp:216, :248),
  run by the studio's backup scheduler.

Test program: tests/workspace_qt/mg2457_backup_restore.cpp (calls createBackup :274/:390/:404,
restoreBackupAsNewWorkspace :279/:427/:439, verifyBackupFolder :281/:351/:424, listBackups :347).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | B then R | backlog.r8_184.ac03; tier_gate; Passed | n/a | no |
| FR-002 | B then R (suggestions are part of the backed-up database) | backlog.r8_184.ac03 (planted changed suggestion caught); tier_gate; Passed | n/a | no |
| FR-003 | B (Named, label: mainwindow.cpp:1026, ws_cli.cpp:880) -> L (reason "named", backup.cpp:247) | backlog.r8_184.ac04 (listed, reason Named, label, verifies :347-351); tier_gate; Passed | "Named backup created and verified." / CLI "backup made and checked:" not checked here | no |
| FR-004 | B (Named) then R | backlog.r8_184.ac04; tier_gate; Passed | n/a | no |
| FR-005 | B then R | backlog.r8_184.ac04 (track digest; planted changed note caught); tier_gate; Passed | n/a | no |
| FR-006 | B -> createBackup -> store write lock refuses `ws.store.busy` (src/workspace/store.cpp:1148) | backlog.r8_184.ac05 (busy refused, backup root empty :390-393); tier_gate; Passed | "Backup failed: ..." (mainwindow.cpp:1020) not checked | no |
| FR-007 | B after acknowledged edits | backlog.r8_184.ac05; tier_gate; Passed | n/a | no |
| FR-008 | R -> verifyBackupFolder (restore.cpp:154) `ws.backup.hash` | backlog.r8_184.ac05 (verify :424-425, restore refused, no target :427-428); tier_gate; Passed | n/a | no |
| FR-009 | R `ws.restore.exists` | backlog.r8_184.ac05 (:439-440, folder unchanged); tier_gate; Passed | n/a | no |
| FR-010 | R reads only the backup; deletion: product removes backups by rotation (backup_schedule.cpp:248 planRotation), the test removes a backup folder directly (:449) | backlog.r8_184.ac03/ac04/ac05 (backupAndRestore re-verifies hash and original summary :281-283); core.workspace_backup_schedule_standalone (rotation); tier_gate; Passed | n/a | no |
| FR-011 | n/a (process): no product file in the feature's change (tasks.md T001-T008 touch tests/ only) | test_workspace_backup, test_workspace_restore, core.workspace_backup_standalone, core.workspace_restore_standalone; tier_gate; Passed | n/a | no |
| SC-001 | as FR-001/FR-002 | backlog.r8_184.ac03; tier_gate; Passed | n/a | no |
| SC-002 | as FR-004/FR-005 | backlog.r8_184.ac04; tier_gate; Passed | n/a | no |
| SC-003 | as FR-006/FR-007 | backlog.r8_184.ac05; tier_gate; Passed | n/a | no |
| SC-004 | as FR-008/FR-009 | backlog.r8_184.ac05; tier_gate; Passed | n/a | no |
| SC-005 | n/a (process) as FR-011 | existing backup/restore tests above; tier_gate; Passed | n/a | no |

## Gaps

None.

Notes (not gaps): the studio has no list view that shows a backup's reason and label; the person picks a backup folder in
a file dialog (mainwindow.cpp:1034), so FR-003's listing is reached only through the scheduler's listing. The
feature's tests drive the library functions directly, not the File menu actions or the CLI commands; the user-visible
backup and restore messages are not checked by them.
