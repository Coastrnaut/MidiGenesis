# Implementation Plan: What is saved of a very big song can be read again

**Branch**: `feat/mg-4922-big-song-archive` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The reader's limit for a stored version follows from the size that the song folder accepts, so there is no second limit that a saved version can exceed. A project file, a recovery
copy, a kept edit and a journal state are measured before they are written, against the limit of their reader. The journal is read from its end.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `Json::Limits` (MG-551), the blob store (MG-321), the project file (MG-020), the recovery journal (MG-122, MG-4202), kept edits (MG-4370)

**Storage**: song folder (SQLite), `.mgproj`, `recovery.mgj`, `kept-edits/*.json`; no format changes

**Testing**: CTest `backlog.mg_4922.*` through `archive_check_check` (real song folder, real archive) and `core.project_limits`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: core library with command lines and desktop window

**Performance Goals**: none; a text below the old limits is read as before

**Constraints**: every written byte stays the same; 64 MiB and 256 MiB stay

**Scale/Scope**: about 12 product files, small changes

## Constitution Check

- Atomic, validated writes: strengthened; the size is checked before the write. Pass.
- Bounded allocation for input from others: a version stays at 64 MiB, a project file at 256 MiB; the memory for reading them grows by about three. Named in the spec. Pass.
- Qt-free core, no network, no provider. Pass.
- Tests with planted faults. Pass.
- Passed features are not reopened and their specs folders are not edited. Pass.

Checked again after the design: no change.

## Design

1. `Json::ownTextLimits(bytes)` (`json.h`): at most `bytes`, and `bytes / 2 + 1` values. A value needs one character and a separator, or is a list and brings two brackets. So no text of
   that size has more values.
2. Stored versions are read with `ownTextLimits(kMaxBlobBytes)`: `decodeEnvelope` (score, plan, wishes; every open, comparison, undo and restore passes here), `keptSong` of the archive check,
   `renderHeads` of the export, and the reading of private marks. The archive import copies the database and opens it through `decodeEnvelope`.
3. `kMaxProjectJsonElements` becomes `kMaxProjectFileBytes / 7 + 1`: in the written form each value has its own line, at least 4 levels deep, and so at least 7 bytes. The header line, which can hold
   the plan's text, is read with the same limits.
4. `checkProjectText(text)` (`project.h`): `project.too_large` above 256 MiB. Called by both `saveProject` functions, `studio snapshot`, `studio export`, `studio lab plant`, `midigenesis_ws export`.
   `writeRecoveryCopy` passes the message on. `writeKeptEdit` checks its own text and is read with `ownTextLimits`.
5. `RecoveryJournal::append` refuses a state whose record is above 256 MiB; `recoverLatest` reads the last 256 MiB of the file and uses `ownTextLimits`.
6. `tooLargeToStore(kind, size, limit)` (`blob_store.h`): the one text for all three stores; the code stays `ws.blob.too_large`.
7. `MainWindow::openLibraryEntry` reads a plain score with `projectJsonLimits` instead of the general limit.
8. `setProjectFileLimitForTest` lowers the 256 MiB in tests, so that a refusal needs no file of that size.

## New wording for the owner

| Where | Text |
|---|---|
| save above 64 MiB | `this version of the song needs 71.3 MiB, and a song folder holds at most 64 MiB for each version; it was not saved` (also `the plan of this version`, `the list of wishes of this version`; other stored parts: `this part of the song's record`) |
| project file, export, recovery copy above 256 MiB | `the project file would be 301.2 MiB, and a project file can hold at most 256 MiB; nothing was written` |
| autosave of a song without a folder, above 256 MiB | `this state of the song needs 301.2 MiB, and the recovery journal can hold at most 256 MiB; it was not added` |
| kept edit above 256 MiB | `the kept edit cannot be written (project.too_large)` |

## Project Structure

```text
include/midigenesis/core/{json,project}.h  include/midigenesis/workspace/blob_store.h
src/core/{json,project}.cpp
src/workspace/{envelope,archive_check,archive_renders,private_present,blob_store,store,kept_edits,disk_fault}.cpp
src/workspace_qt/sqlite_store.cpp  src/gui/mainwindow.cpp
src/cli/studio/{studio_commands,studio_album_export,studio_lab,studio_core}.cpp  src/cli_ws/ws_cli.cpp
docs/cli/README.md
tests/core_standalone/project_limits_check.cpp  tests/core/r6_archive/archive_check_check.cpp  tests/core/CMakeLists.txt
```

## Complexity Tracking

None.
