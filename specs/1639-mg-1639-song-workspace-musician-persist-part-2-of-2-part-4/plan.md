# Implementation Plan: A moved portable archive opens offline with every linked asset

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Export (`exportArchive`, `include/midigenesis/workspace/archive.h:126`) already packs each `ArchiveAsset` under
`assets/<name>` and records `(name, licence)` and each entry's SHA-256 in `mgarchive.json`; import
(`importArchiveAsNewWorkspace`, `archive_import.h:66`; copy loop `src/workspace/archive_import.cpp:231-250`) copies
the assets into `<song>/assets/` and writes `assets/LICENCES.json` with name, licence and sha256. The source path
(`ArchiveAsset::sourcePath`) is only read at export. This feature adds one Qt-free read call,
`ws::listImportedAssets(songFolder)`, that reads `assets/LICENCES.json` and checks each named file in `assets/`
(present, missing, changed by SHA-256 via `sha256File`, `core/project.h:43`), plus the acceptance check: a QtTest
that exports a real SQLite song with two assets, moves the archive, deletes the source folder and asset files, imports
it and lists the assets.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; MG-353 archive, MG-354 import, `sha256File`
**Storage**: none new (reads the listing import already writes)
**Testing**: QtTest `tests/workspace_qt/test_moved_archive_assets.cpp` (needs real SQLite for export, like
`test_workspace_archive_import`), registered in `tests/workspace_saving.cmake` as
`backlog.cap_0229.ac04_moved_archive_opens_offline`; plus `listImportedAssets` cases run in the same test
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + test
**Performance Goals**: one hash per asset (at most 64 assets, `kMaxArchiveAssets`)
**Constraints**: mg_core Qt-free (the new call is in `src/workspace`); no format change; no network
**Scale/Scope**: about 80 lines and one test (under 3 h)

## Constitution Check

- Qt-free core: `listImportedAssets` is in mg_core; Qt only in the test (mg_workspace_qt for SQLite). PASS
- Single durable workspace service / atomic commits: nothing new is written. PASS
- Stored projects replay unchanged: no manifest or record field added; old archives import as before. PASS
- Offline: neither call takes a network or provider object. PASS
- Song kinds: workspace songs only (a classic `.mgproj` has no archive). PASS

## Project Structure

### Documentation (this feature)

```text
specs/1639-mg-1639-song-workspace-musician-persist-part-2-of-2-part-4/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/imported-assets.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/archive_import.h   ImportedAssetState, ImportedAsset, ImportedAssetList, listImportedAssets
src/workspace/archive_import.cpp                 implementation beside the copy loop (module glob, no CMake edit)
tests/workspace_qt/test_moved_archive_assets.cpp the acceptance test
tests/workspace_saving.cmake                     registration inside the `if(COMMAND mg_add_qtest AND TARGET mg_workspace_qt)` block
```

**Structure Decision**: the listing reader sits with the code that writes the listing, so both use the same constants
(`kImportedAssetsFolder`, `kImportedLicencesFile`).

## Complexity Tracking

None.
