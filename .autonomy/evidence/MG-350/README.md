# MG-350 Disk failure handling: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_disk_fault_standalone` built against the stub and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest (workspace, backup, restore, disk, studio, ux, docs, governance, keyboard, focus, research, crash, durability, sqlite, autosave): 137/137 passed; after the convergence change backup|disk|restore 9/9 passed |
| core-build.log, core-ctest.log | Qt-free core-only builds (appended) and `workspace|orchestration` core tests: 33/33 passed |
| test_workspace_disk_faults-output.txt | QtTest output, including how the read-only file was refused on this host |

Faults and how they were produced (real vs simulated):

| Fault | Injection | Kind |
|---|---|---|
| Disk full | the connection's maximum page count set to the file's current size; the SQLite engine itself returned "database or disk is full" (ws.store.disk_full) | REAL engine error, not a full drive |
| Locked | a second connection held BEGIN IMMEDIATE; the store's busy timeout expired (ws.store.busy) | REAL |
| Permission denied | the database file's read-only attribute set before opening; on this host the open succeeded and the write was refused (ws.store.permission) | REAL |
| I/O error | the adapter's test statement hook reported ws.store.io at the COMMIT statement | SIMULATED |

What the tests show. For each fault: the save status is failed (never saved), paid work is paused (critical persistence
unavailable), the stored head, version count and event count read by a fresh connection are unchanged, the integrity
check is clean, and (for full, locked and I/O) after the fault is removed an explicit retry stores the change exactly
once. A recovery copy written while the disk was "full" loads back as the unsaved music. Core (memory store): the
classification table (six kinds, plain messages and actions without paths), a failed commit through the autosave never
saved and retried once, recovery copies (new file, a "-2" name for the same second, the song folder and missing folders
refused, the suggested folder never inside the song folder). Studio (real lock): the save badge tooltip names "Another
program is holding the song file", the action, Retry save and Save Recovery Copy; the copy is written outside the song
folder and loads equal to the music shown; Retry save after the lock is released clears the failure. Backup status
sentences now include the classified action for store-level causes (MG-348 status).

Also updated: capability map and keyboard reference (Edit > Save Recovery Copy..., access key Y), UX inventory.

Limits: no physically full or failing drive, no network share; the I/O error is simulated. Recovery copies are plain
project files (.mgproj) and do not carry the version history.
