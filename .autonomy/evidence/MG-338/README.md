# MG-338 Atomic revision commit: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1 (QSQLITE, SQLite 3.53.0); oracle: Python sqlite3 3.49.1. Light-check policy: Release build +
targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | New tests failing against stubbed store methods (before implementation) |
| build-release.log | Full Release build (/W4 /WX clean) |
| ctest-release.log | `workspace|governance.|docs.|research` subset: 68/68 passed |
| fault-oracle-verbose.log | governance.workspace_fault_oracle: 25 statements, 50 faults, 49 before, 1 after (after-phase COMMIT, reported failure), 0 partial |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and workspace core tests: 9/9 passed |

Limits: statement-level faults inside one process (test hook in the adapter), judged by an independent reader. No
VFS-level I/O faults, unsynced-write reordering or power loss were simulated; nothing about hardware durability is
claimed. User-profile paths in logs are replaced by %USERPROFILE%.
