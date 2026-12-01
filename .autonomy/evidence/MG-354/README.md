# MG-354 Archive import: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | the three tests built against the stub and failing (0/3) |
| build-release.log | Release build, /W4 /WX clean, exit 0 |
| ctest-release.log | Release ctest `workspace|sqlite|ws_|studio_backup|ux.|governance|docs|research`: 154/154 passed |
| test_workspace_archive_import-output.txt | QtTest output (6 passed incl. init/cleanup) after the convergence fix |
| build-release-convergence.log, ctest-convergence.log | rebuild and `archive|studio_backup|workspace_migration` 7/7 after T013 (newer schema refused at gate 2) |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace` core tests: 47/47 passed (rerun after T013) |

What the tests show. Core (archives crafted in memory by a test-only raw writer; none committed): the name table accepts
plain names (including UTF-8, a leading dot, `console.txt`, `com10.txt`) and refuses 20 hostile spellings (traversal,
absolute, drive and drive-relative, backslashes, device names with and without extension and with a superscript digit,
trailing dot or space, empty and dot components, folder names, control and reserved characters, invalid UTF-8, a
241-byte name); 36 hostile archives are each refused with the expected code - 11 path spellings, folder entry, DOS
directory attribute, UNIX symlink, UNIX FIFO, UNIX directory, exact and case duplicates, encryption, data descriptor,
deflate, a bomb declaring 1 GiB from 1 KiB, a zero-size entry declaring data, a stored size mismatch, an oversize asset
and too many entries under tight limits, an unknown entry, an asset in a subfolder, manifest not first, manifest not
JSON, an asset whose bytes differ from the manifest hash (refused while extracting into staging), an entry not listed,
a size different from the manifest, overlapping entries, a local header mismatch and a truncated file - and after every
refusal there is no target folder, no `.importing-*` staging folder and no file named `evil` or `x` in the test folder
or its parent, and no path in the message; existing and missing-parent targets are refused. Real SQLite: a song (13 main
versions, a draft branch with 2, one asset with a licence) exported with MG-353 and imported into a new folder has the
same version ids, heads, blob digest and workspace id, a `workspace.restored` and an `archive.imported` event naming the
archive id, the asset byte-identical in `assets/` and `assets/LICENCES.json` with its licence; the archive file and the
source database (journal folded) are byte-identical before and after; nothing else appears in the parent folder; an
existing empty folder is refused and stays empty; a byte-flipped archive is refused (`ws.archive.crc`/`ws.archive.hash`)
and a consistent archive whose manifests claim a newer schema is refused at gate 2 with `ws.restore.schema` before anything
is extracted (convergence task T013; before it the refusal came later as `ws.backup.mismatch`), with nothing created. Studio: File > Import Portable
Archive as New Workspace... exists; `MainWindow::importArchive` imports an exported song into a new folder and refuses a
second import into the same folder (`ws.import.exists`), the open song unchanged.

Limitations: only MidiGenesis archives (stored entries) are importable; S773 was read at abstract level; archives from
other tools or machines were not used.
