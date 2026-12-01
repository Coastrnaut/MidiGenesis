# MG-353 Portable archive: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | the three tests built against stubs and failing (0/3) |
| build-release.log | Release build, /W4 /WX clean, exit 0 |
| ctest-release.log | Release ctest `workspace|sqlite|ws_|studio_backup|ux.|governance|docs|research`: 140/141 passed; `ux.inventory_drift` failed under the parallel load and passed when rerun alone (ctest-ux-inventory-rerun.log) and in ctest-targeted.log |
| ctest-targeted.log | `workspace_archive|test_studio_backup|ux.inventory|workspace_migration`: 7/7 passed |
| test_workspace_archive-output.txt | QtTest output (7 passed incl. init/cleanup) after the candidate was added to the fixture |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace` core tests: 38/38 passed |

What the tests show. Core: CRC-32 of "123456789" = cbf43926 (incremental equals one-shot); a container with an empty,
a small and a 3 MiB entry reads back bit-exact and is byte-identical when written twice; an existing target is refused;
truncated files and files without an end record are refused; a local header whose CRC differs from the central record
is reported; an entry pointing at another entry's local header (overlap) and more entries than the limit are refused;
a flipped data byte is detected while extracting and the partial file removed; the mg.archive/1 manifest round-trips
with canonical bytes and refuses unknown schema, uppercase hashes, unknown transcript policy, empty or 301-byte
licences, assets without an entry and oversize text; exporting a store without a snapshot format is refused with
nothing left, and target rules (extension, missing folder, existing file) and the transcript policy are checked first.
Real SQLite (song with 45 version objects: 40 on main, 3 on a draft branch, the initial one and a stored role
candidate; a named checkpoint; a transcript; the last 10 versions only in the write-ahead journal while a reader held an
older snapshot): one archive with exactly mgarchive.json, backup/manifest.json and backup/backup.sqlite, no -wal/-shm
entry, nothing else left in the output folder; every entry's SHA-256 and size recomputed by the test equal the
manifest; the snapshot alone in an empty folder has header bytes 18/19 = 1 (rollback journal), opens read-only and has
the same version ids, heads, blob digest and record counts as the live song, no transcript rows, and the stored role
candidate listed; the live song keeps its transcript; the archive bytes contain no "sk-ant-", no transcript ciphertext
or text, no "C:\Users" or "C:/Users" and no source folder path; inspectArchive accepts the archive and refuses a copy
with one flipped byte; two assets with licences are listed and hashed (5 entries); every refusal (existing target, wrong
extension, missing folder, asset without licence, unsafe, hidden, duplicate-by-case and folder assets, licence with a
line break, KeepProtected) leaves the output folder unchanged with no path in the message. Studio: File > Export
Portable Archive... exists; `MainWindow::exportArchive` writes the file, refuses a second export to the same name
(`ws.archive.exists`, size unchanged) and leaves the open song's head unchanged.

Limitations: no ZIP64 (4 GiB limit); no compression; third-party ZIP tools and a second machine were not used; the
licence statements are recorded as typed.
