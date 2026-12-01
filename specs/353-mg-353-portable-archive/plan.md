# Implementation Plan: MG-353 Portable archive

**Branch**: `worktree-agent-a603427acd7d46769` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free mg_core units. `archive_container.h`: CRC-32, `writeContainer` (stored-only ZIP subset: local headers,
central directory, end record; fixed 1980-01-01 timestamps for reproducible bytes; two passes per file source with the
second pass re-checking size and CRC; refuses an existing target), `readContainerDirectory` (end record at the end,
single disk, central directory inside the file, every local header present and compared with its central record,
entry data before the directory, no overlapping entries, limits) and `extractContainerEntry` / `readContainerEntry`
(stored only, CRC-32 checked while copying, never overwrite). `archive.h`: the `mg.archive/1` manifest codec,
`exportArchive(live, request, opener)` and `inspectArchive(archive, scratch, opener)`.

Export: validate target (`.mgarchive`, folder exists, file absent) and assets (FR-008); stage
`<folder>/.mgarchive-staging-<8 hex>/`; `createBackup` (MG-347: engine snapshot, rollback journal, export exclusions
scrubbed, verified) into it; hash the two backup files and the assets; write `mgarchive.json` first, then
`backup/manifest.json`, `backup/backup.sqlite`, `assets/*` into `<folder>/.<name>.partial-<8 hex>`; inspect it into
`<staging>/verify/` (independent re-read: CRC, SHA-256, size, exact entry set, backup-folder verification); publish by
creating a hard link with the target name (fails if the name exists) and removing the partial name, or, where hard
links are unsupported, by a rename after an existence check; remove staging always.

Studio: `StudioDocument::exportArchive(target)` (flushes pending edits, calls `exportArchive` with the document's
store and `sqliteStoreOpener()`), File > Export Portable Archive... (`actionExportArchive`) and
`MainWindow::exportArchive(path)` returning one sentence; keyboard, capability and UX inventory rows.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the studio action only
**Primary Dependencies**: MG-347 `createBackup`, `verifyBackupFolder`, `sha256File`; MG-492 export exclusions
**Storage**: no schema migration
**Testing**: `core.workspace_archive_standalone` (Qt-free: CRC-32 known vector "123456789" = cbf43926; container
round trip incl. an empty entry and a 3 MiB entry; directory refusals: truncated file, no end record, entry data
overlapping, local header disagreeing; manifest codec round trip and refusals; export with a memory store's scripted
snapshot is refused (`ws.store.not_supported`) and leaves nothing); `test_workspace_archive` (Qt, real SQLite: workspace
with 30 versions, a branch, a session with tasks/candidates/proposal/decision, a transcript; last versions only in the
journal; export; independent oracle: container entries exactly the four expected names, no `-wal`/`-shm`, SHA-256 per
entry recomputed by the test, snapshot header bytes 18/19 = 1, the snapshot copied alone into an empty folder opens and
lists every live version id, head and record count; transcript tables empty; archive bytes contain no "sk-ant-", no
"C:\\Users", no source folder path, no transcript ciphertext; live workspace unchanged (versions, heads, transcript);
assets with licences listed and hashed; refusals leave no files: existing target, bad extension, missing folder, asset
without licence, unsafe/duplicate asset names, asset that is a folder; a byte-flipped archive fails `inspectArchive`);
`test_studio_backup` extended: action object name, `MainWindow::exportArchive` success sentence
**Constraints**: no absolute paths in messages; never overwrite; no network; 4 GiB limit (no ZIP64)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: container, manifest, export and inspection in mg_core; engine work via the MG-347 store port |
| III Modular | Pass |
| IV Bounded input | Pass: entry count, name length, manifest size, archive size limits |
| V Test-first | Pass |
| VI Honest evidence | Pass: real files; byte-flip corruption labelled as injected |
| VII Privacy | Pass: transcripts excluded, no keys, no paths |
| Studio 2.0 | Pass: archive is the transfer format; live store only read |

Post-design re-check: pass.

## Interfaces

See [contracts/archive.md](contracts/archive.md) and [data-model.md](data-model.md).

## Thread / transaction boundaries

Export runs on the caller's thread (the studio's GUI thread, like Back Up Now) outside any transaction; the snapshot is
one read of committed state by the engine (MG-347). No lock is held on the live workspace after the snapshot.

## Project Structure

```text
include/midigenesis/workspace/archive_container.h, archive.h   (new, mg_core)
src/workspace/archive_container.cpp, archive.cpp               (new)
src/gui/document.{h,cpp}, src/gui/mainwindow.{h,cpp}           (studio action)
tests/core_standalone/workspace_archive_check.cpp
tests/workspace_qt/test_workspace_archive.cpp
tests/gui/test_studio_backup.cpp                               (extended)
tests/workspace_saving.cmake
docs/round3/research/mg-353-portable-archive.md; docs/round3/ux/* (rows)
```

## Complexity Tracking

Own container code instead of a ZIP library: the project vendors no compression library and Qt's zip writer is
private API; the stored-only subset is about 300 lines and keeps import validation (MG-354) exact.
