# MG-347 Backup creation: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_backup_standalone` built against the stub `backup.cpp` and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest (workspace incl. backup, orchestration, session, journal, crash, studio recovery/shutdown/autosave/checkpoint, durability, sqlite, budget, routing, composer, docs, governance, research): 120/120 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|orchestration` core tests: 30/30 passed |
| test_workspace_backup-output.txt | QtTest output with the measured time |

What the tests show. Real SQLite files: 106 versions, the last five committed while a second reader connection held an
older snapshot so they stayed only in the write-ahead journal (journal 4,190,072 bytes, no fold); the VACUUM INTO
backup was created and verified in 36 ms on this host; the manifest equalled the one recomputed from the copy; the
backup folder held exactly backup.sqlite and manifest.json and no staging folder remained; the copy, copied to a new
folder and opened writable there, had all 106 version ids with identical envelope hashes and the same head, a clean
integrity report, and no transcript rows or settings, while the live workspace kept its transcript; event count and
heads of the live workspace were unchanged; a byte-flipped copy (ws.backup.hash) and a manifest with one version removed
(ws.backup.mismatch) were rejected; a backup was refused while a write transaction was open (ws.store.busy) and left
nothing behind; a read-only second opener could back up, and includeTranscripts kept the transcript. Core (memory store
with a scripted snapshot): manifest codec round trip and canonical bytes, folder name format, publish of exactly two
files, failures at snapshot / open / integrity / identity / label / root publish nothing, an existing name is refused,
listing reports an unreadable manifest, no absolute path in any error message.

Also in this branch before MG-347: the request journal x task lifecycle integration fix (see
.autonomy/evidence/integration-journal-lifecycle/) and a UX inventory regeneration after merging the MG-342..346 branch.

Limits: process-level evidence on one host; no power-cut, removable-media or network-share result; backups are not
encrypted. User-profile paths in logs, if any, would be replaced by %USERPROFILE% (none present).
