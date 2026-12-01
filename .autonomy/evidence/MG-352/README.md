# MG-352 Migration safety: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase.log | `core.workspace_migration_safety_standalone` and `test_workspace_migration` built against stubs and failing (2/2) |
| build-release.log | Release build after merging main (MG-347..351), /W4 /WX clean, exit 0 |
| ctest-release.log | Targeted Release ctest `workspace_migration`: 2/2 passed |
| ctest-workspace-regression.log | Release ctest `workspace|sqlite|ws_` (all workspace, SQLite adapter, crash, backup, restore, power-loss, CLI tests): 77/77 passed |
| test_workspace_migration-output.txt | QtTest output (10 passed incl. init/cleanup) with the measured time |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and `workspace_migration|workspace_backup|workspace_restore` core tests: 4/4 passed |

What the tests show (real SQLite files, oracles on an independent raw read-only connection and file SHA-256 values):
fixtures at schema 5 and 1 built from the embedded migrations with known rows (write-ahead journal, closed cleanly);
opening them writable published exactly one verified safety copy (`migration-backups/pre-v<from>-to-v6-...`, exactly
two files, manifest size and SHA-256 equal, the copy at the old user_version and old recorded migrations, integrity ok,
no foreign key problems, same rows) and then upgraded the song to schema 6 with the same rows; current and fresh
workspaces wrote no copy; an unusable safety-copy root refused the open with `ws.migration.backup`, no path in the
message, and the file's SHA-256 unchanged; a failure injected before every migration statement from schema 1 left the
file at schema 1, integrity ok, same rows, with the copy; a child process killed (TerminateProcess) inside the
migration transaction at the first, middle and last statement left the file at schema 1 with the same rows, and the
next open completed the upgrade (second copy); a schema 7 file was refused writable and read-only (`ws.schema.newer`)
with zero bytes changed and no copy; a read-only open of a schema 5 file was refused (`ws.store.read_only`) without a
copy and unchanged. Legacy `.mgproj` sources stay untouched by import (existing `core.workspace_legacy_import_standalone`,
part of the core suite).

Limitations: process termination exercises the engine's own rollback, not disk caches; no hardware power cut was
performed. The safety copy was not opened by an actual older MidiGenesis release. No new schema migration was added
(next free remains 0007).
- ctest-governance.log: governance/docs/research checks 55/55 passed
