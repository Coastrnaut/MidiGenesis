# MG-349 Restore verification: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_restore_standalone` built against the stub and failing |
| build-release.log | Release builds, appended: the first attempt failed to compile the new Qt test (missing include, the two error lines); the following builds are clean (/W4 /WX, exit 0) |
| ctest-release.log | Targeted Release ctest (workspace, backup, restore, studio, ux, docs, governance, keyboard, focus, research, crash, durability, sqlite): 134/134 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|orchestration` core tests: 32/32 passed |
| test_workspace_restore-output.txt | QtTest output with the refusal code of each injected damage |

What the tests show. Real SQLite files: a 31-version workspace was backed up (MG-347) and restored into a new folder
while the original stayed open: every version id has the same envelope hash, the head is the same, the restored
workspace's newest event is `workspace.restored` naming the backup; the original's history, head and event count, its
database file hash (journal folded before both measurements) and the backup folder's two file hashes are unchanged; no
staging folder remains; restoring again into the same folder is refused (ws.restore.exists). Damage INJECTED BY THE
TEST is refused before any workspace appears, leaving no target or staging folder: flipped bytes (ws.backup.hash),
truncated copy (ws.backup.hash), a manifest with one version removed (ws.backup.mismatch), a score blob deleted on a
raw connection with the manifest rewritten to match the damaged copy (ws.backup.integrity: the engine's foreign-key
check), a newer schema in the manifest (ws.restore.schema). Core (memory store, scripted engine checks): a version's
envelope damaged while the engine checks pass and the manifest matches is refused by the decode of every version
(ws.restore.content); an existing target and a newer schema are refused before anything is read or opened. Studio: File
> Restore Backup as New Workspace... exists (access key R); `MainWindow::restoreBackup` restores a named backup into a
new folder, refuses a damaged backup with its reason and creates nothing, the open song's head is unchanged, and the
messages carry no paths. Capability map, keyboard reference and UX inventory updated.

Limits: corruption is injected by the tests; no failing medium. The restored workspace keeps the backup's workspace
identity; opening it in the studio is the person's next step.
