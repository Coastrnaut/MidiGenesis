# Implementation Plan: MG-354 Archive import

**Branch**: `worktree-agent-a603427acd7d46769` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `archive_import.h` (mg_core). `validateArchiveEntryName(name)` applies the name rules (FR-001).
`validateArchiveEntries(archive, limits)` is gate 1: `readContainerDirectory` (end record, single disk, header
positions, no overlap, entry count, name length), then for every entry in order: name rules (`ws.archive.path`),
regular-file type from the external attributes - UNIX host (made-by upper byte 3) with a file type other than regular
is `ws.archive.link`, a DOS directory attribute or a trailing slash is `ws.archive.path` - duplicates ignoring ASCII case
(`ws.archive.duplicate`), encryption (flag bits 0 and 6) or data descriptor (bit 3) (`ws.archive.method`), declared
expansion: uncompressed > compressed x 100, or compressed 0 with data, or stored with unequal sizes (`ws.archive.ratio`),
method other than 0 (`ws.archive.method`), allowed entry set and per-kind size limits plus the declared total
(`ws.archive.entries` / `ws.archive.limit`), local header agreement (`ws.archive.format`). Gate 2 reads only
`mgarchive.json` (1 MiB limit), parses `mg.archive/1` and compares its entry list with the directory
(`ws.archive.manifest` / `ws.archive.entries`). `importArchiveAsNewWorkspace(archive, target, dbFileName, opener,
limits, now)` refuses an existing target or a missing parent (`ws.import.exists` / `ws.import.target`), runs gates 1-2,
then gate 3: `inspectArchive` (MG-353) into `<parent>/.importing-<8 hex>/x` (checksums, SHA-256, sizes, backup
verification), then MG-349 `restoreBackupAsNewWorkspace(<x>/backup, target, dbFileName, opener, now)`, then opens the
new database writable through the opener and appends one `archive.imported` event (archive id, archive time, asset
count), copies assets to `<target>/assets/` with `LICENCES.json`; any failure after the restore removes the target;
the staging folder is always removed. Studio: `MainWindow::importArchive(archive, target)` and File > Import Portable
Archive as New Workspace... (`actionImportArchive`), keyboard/capability/UX inventory rows.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt Widgets for the studio action only
**Primary Dependencies**: MG-353 container/inspection, MG-349 restore, `StoreTransaction::appendEvent`
**Storage**: no migration
**Testing**: `core.workspace_archive_import_standalone` (Qt-free, crafted archives from a test-only raw writer): name
rule table (accepted and refused names); one refusal per hostile case (at least 20: `../evil`, `assets/../../evil`,
`/abs`, `C:/x`, `assets\..\x`, `assets/CON`, `assets/nul.txt`, `assets/a.`, `assets/a `, `assets//x`, `./x`,
`assets/` folder entry, DOS directory attribute, UNIX symlink, UNIX FIFO, duplicate exact, duplicate by case,
encrypted, data descriptor, deflate method, bomb ratio, stored size mismatch, compressed 0 with data, oversize asset
over a tight limit, too many entries, unknown entry, manifest not first, manifest not JSON, manifest hash wrong,
manifest missing an entry, overlapping entries, local header mismatch, truncated file); after each refusal: the target
does not exist, no `.importing-*` folder, no file named `evil`/`x` in the test root or its parent;
`test_workspace_archive_import` (Qt, real SQLite): export then import into a new folder (versions, heads, record
counts, candidate, `archive.imported` event, assets and LICENCES.json), the archive's SHA-256 and the source database
unchanged, existing target refused, a newer-schema archive refused, a hash-tampered archive refused with nothing created;
`test_studio_backup` extended with the import action
**Constraints**: messages without absolute paths; entry names in messages escaped and at most 60 characters

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass |
| IV Bounded input | Pass: every limit explicit; hostile input refused before extraction |
| V Test-first | Pass |
| VI Honest evidence | Pass: crafted archives labelled as test-made |
| VII Privacy | Pass |
| Studio 2.0 | Pass: new workspace only, no destructive default |

Post-design re-check: pass.

## Interfaces

See [contracts/archive-import.md](contracts/archive-import.md) and [data-model.md](data-model.md).

## Project Structure

```text
include/midigenesis/workspace/archive_import.h, src/workspace/archive_import.cpp   (new, mg_core)
src/gui/mainwindow.{h,cpp}                                                         (studio action)
tests/core_standalone/workspace_archive_import_check.cpp
tests/workspace_qt/test_workspace_archive_import.cpp
tests/gui/test_studio_backup.cpp, tests/workspace_saving.cmake
docs/round3/research/mg-354-archive-import.md; docs/round3/ux/*
```
