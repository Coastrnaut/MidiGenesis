# Implementation Plan: MG-349 Restore verification

**Branch**: `worktree-agent-a9d39b3f4f9744adb` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `restore.h`: `verifyBackupForRestore(dir, opener)` runs MG-347 `verifyBackupFolder` (exact files, SHA-256 and
size, integrity/foreign keys/blob re-hash, recomputed summary) after refusing a manifest whose schema version is outside
1..kSchemaVersion (`ws.restore.schema`), then opens the copy read-only through `WorkspaceService::open` and decodes
every stored version with `snapshotAt(id)` (envelope plus every referenced blob, hash-verified); one failure →
`ws.restore.content`. `restoreBackupAsNewWorkspace(dir, target, opener, now)` refuses an existing target
(`ws.restore.exists`), verifies, copies the file into `<parent>/.restoring-<target name>-<8 hex>/workspace.sqlite`
(copy refuses to overwrite), re-hashes it, opens it writable through the opener (normal migrations for older schemas),
appends a `workspace.restored` event (backup id, manifest time), re-runs the integrity report, closes, and renames the
staging folder to the target. Any failure removes staging; the backup and the original are never opened writable. The
studio adds File > Restore Backup as New Workspace... (`MainWindow::restoreBackup(backupDir, target)` used by the
action after two folder prompts) with a plain result message.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio action only)
**Primary Dependencies**: MG-347 backup verification, WorkspaceService (snapshotAt), SQLite opener
**Storage**: no migration; restored workspaces may be migrated by the existing migrations on open
**Testing**: `core.workspace_restore_standalone` (Qt-free with scripted copy store: existing target refused, schema
newer refused, staging removed on each failure, report fields); `test_workspace_restore` (Qt, real SQLite: restore into a
new folder equals every original version and head and has the restored event; original open during the restore keeps
its file hash (journal folded before both measurements), version list, heads and event count; backup folder hashes
unchanged; refused: flipped bytes (`ws.backup.hash`), truncated copy, manifest altered (`ws.backup.mismatch`), a score
blob deleted on a raw connection with the manifest rewritten to match (`ws.restore.content` or integrity), schema
newer (`ws.restore.schema`), existing target; no target or staging folder after each refusal);
`test_studio_backup` extended: restore action object name, restore via `MainWindow::restoreBackup` reports success
**Constraints**: never overwrite; no paths in messages; no network

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass |
| III Modular | Pass |
| IV Bounded input | Pass: manifest size limit, exact folder contents |
| V Test-first | Pass |
| VI Honest evidence | Pass: real files; corruption injected by the test is labelled |
| VII Privacy | Pass: no paths in errors |
| Studio 2.0 recovery | Pass: restore as new workspace, no destructive default |

Post-design re-check: pass.

## Interfaces

See [contracts/restore.md](contracts/restore.md) and [data-model.md](data-model.md).
