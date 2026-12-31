# Implementation Plan: Archive size estimate before export

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free `estimateArchive` adds up what an archive export would hold (stored content by kind, the data-only renders,
each attached file, an allowance for the archive's own records) and names the dominant parts. `studio export --format
archive` returns it in its result, in the dry run and in the real export (beside the real size).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace), studio commands (src/cli/studio) |
**Storage**: none new | **Testing**: one Qt-linked check program (the SQLite store is needed for a real archive) |
**Target Platform**: Windows x64 (CI Linux, macOS) | **Constraints**: archive bytes and the export manifest unchanged |
**Scale/Scope**: about 2.5 h

## Code read

- include/midigenesis/workspace/archive.h:57-62 `ArchiveAsset{name, licence, sourcePath}`, :90-110 `ArchiveRequest`
  (transcripts, localDrafts, renders, assets, compact), :111-122 `ArchiveReport{bytes, renderBytes, ...}`, :129
  `exportArchive`. src/workspace/archive.cpp:380-430: the archive holds backup/manifest.json, backup/backup.sqlite (a
  backup with transcripts and local-only drafts left out by default), assets/<name>, renders/... from `renderHeads`.
- include/midigenesis/workspace/archive_renders.h:38-59 `ArchiveRenderSet{files, bytes()}`, `renderHeads(StoreReader&)`.
- include/midigenesis/workspace/storage_budget.h:49-78 `StorageReport{kinds, ...}`, `measureStorage(StoreReader&)`,
  `storageConsumers` (musician names per kind, largest first; kind "draft" = unsaved drafts).
- src/cli/studio/studio_album_export.cpp:210-260 `cmdExport` option checks; :436-458 the archive branch (dry run pushes
  `fileEntry(name, nullopt, nullopt)`; real run calls `ws::exportArchive` and pushes the real bytes); :483-495 the result
  `j` (outcome, format, revision, files, manifest, written, ...); :1340-1390 the command's schema and examples.
- src/gui/mainwindow.cpp:902, :2449 File > Export Portable Archive (studio window).
- tests/qt/CMakeLists.txt:160-166 and tests/workspace_cli.cmake:18-22 (Qt-linked workspace programs, SQLite store,
  `mg::ws::run` through mg_ws_cli).

## Design

- New include/midigenesis/workspace/archive_estimate.h, src/workspace/archive_estimate.cpp (mg_core globbed):
  - `struct ArchivePart { std::string kind; std::string text; std::uint64_t bytes = 0; }` (kind: a stored kind name,
    "renders", "asset:<name>", "records").
  - `struct ArchiveEstimate { std::uint64_t bytes = 0; std::vector<ArchivePart> parts; std::vector<ArchivePart> dominant;
    bool compact = false; }` (parts largest first, ties by kind; sum == bytes).
  - `Result<ArchiveEstimate> estimateArchive(StoreReader& reader, const ArchiveRequest& request)`: `measureStorage` kinds
    via `storageConsumers` (every stored draft counts; those only on this computer are left out unless `localDrafts == Included`); `renderHeads(reader).bytes()` when
    `request.renders` (text "Listening copies of each branch"); each asset: name checked with `validArchiveAssetName`,
    size by `fs::file_size` of a regular file, else `ws.archive.asset` (the export's code); records part =
    `kArchiveRecordsBaseBytes + content / 16` (base calibrated once at implementation from the archive of an empty
    song, documented in the header). Dominant: parts with `bytes * 5 >= total`, at most 3; else the first part.
  - `Json archiveEstimateJson(const ArchiveEstimate&)` -> `{"bytes", "parts": [{"kind","text","bytes"}],
    "dominant": [kind...], "text", "compact_may_be_smaller"}`; `std::string archiveEstimateText(...)`:
    "About 3.1 MB; most of it: cover-art.png (2.0 MB), Notes and tracks (0.7 MB)".
- studio_album_export.cpp archive branch: after the persistent-store check, `auto rd = inv.store->read();
  auto est = ws::estimateArchive(*rd.value(), request)` (request built before the dry-run branch, same fields); refusal
  passed on; `j["archive_estimate"] = ws::archiveEstimateJson(est)` for format archive only; the manifest is unchanged.
  Schema text (:1340-1390) gains the optional `archive_estimate` property.
- Split for the studio window slot: mainwindow.cpp File > Export Portable Archive shows `archiveEstimateText` before
  the save dialog.

## Constitution Check

Qt-free core (the estimate lives in mg_core; only the test links the SQLite store); offline; no provider, spend or
metric rows; nothing stored; transcripts not read. Export bytes unchanged (FR-005). Song kinds: workspace songs (the
studio refuses an archive without a persistent store, studio.host.no_persistent_store). PASS; post-design PASS.

## Project Structure

```text
include/midigenesis/workspace/archive_estimate.h       (new)
src/workspace/archive_estimate.cpp                     (new)
src/cli/studio/studio_album_export.cpp
tests/workspace_qt/archive_estimate_check.cpp          (new)
tests/workspace_cli.cmake                              (registration after line 22)
```

## Complexity Tracking

About 2.5 h; the window part is a split. No further split.
