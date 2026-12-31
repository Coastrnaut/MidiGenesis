# Implementation Plan: An archive never says it is complete while something is left out

**Branch**: `feat/mg-4921-archive-names-what-is-missing` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The export picks `main` first for the readable copies and returns the branches that got none, with the reason. Every route prints that list through one shared text. Before
an archive gets its name the export runs the import's own checks on it, so an archive that is reported as made can be imported.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MG-353/676 (export, readable copies), MG-354 (import checks), MG-2645 (`check-archive`), MG-4207 (exchange records)

**Storage**: `.mgarchive` file; format unchanged (`mg.archive/1`, `mg.archive.renders/1`)

**Testing**: CTest: `core.r6_archive_data_only`, `backlog.r8_372.*` (`archive_check_check`, `check_archive_cli.cmake`), `test_ws_cli_backup`, `cli.archive_deep_path`, `test_studio_backup`
(offscreen window)

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: core library with command lines and desktop window

**Performance Goals**: one more read of the archive's directory per export

**Constraints**: archives of songs under the limits keep their bytes

**Scale/Scope**: one new header, six changed product files

## Constitution Check

- Atomic, validated writes: strengthened; the check runs before the name is given. Pass.
- Qt-free core, no network, no provider. Pass.
- Tests with planted faults. Pass.
- Passed features (MG-353, 676, 2645) are not reopened and their specs folders are not edited. Pass.

Checked again after the design: no change.

## Design

1. `include/midigenesis/workspace/archive_limits.h` (new): `ImportLimits`, `kMaxRenderedHeads`, `kMaxRenderEntryBytes`, moved from two headers, plus `maxRenderBytes`.
2. `src/workspace/archive_renders.cpp` `renderHeads`: `main` first, then newest first; a copy above the limit is dropped before it is analysed and takes no place; returns
   `withoutCopy` (branch, version, reason). `headsWithoutCopyLines` makes the sentences.
3. `src/workspace/archive_import.cpp` `archiveEntryLimit(name, limits)`: the size limit of an entry, used by `validateArchiveEntries` and by the export.
4. `src/workspace/archive.cpp` `exportArchive`: refuses a part above its limit by name; runs `validateArchiveEntries` and `readArchiveManifest` on the partial file; reports `withoutCopy`.
   `ArchiveRequest::limits` is for tests.
5. `src/workspace/archive_check.cpp`: `without_readable_copy` and one entry in `not_established`.
6. `src/cli_ws/ws_cli.cpp`, `src/cli/studio/studio_album_export.cpp`, `src/gui/mainwindow.cpp`: print them. `kArchiveLeftOut` in `archive.h` is the one text of what an archive never holds.

## New wording for the owner

| Where | Text |
|---|---|
| all three exports | `left out: the readable copies (MIDI file and list of notes) of 6 branches, because an archive has room for 64: 'b01', 'b02', ...; a restore returns these branches with every version` |
| all three exports | `left out: the readable copies (MIDI file and list of notes) of 1 branch, because a file would be larger than 16 MiB: 'x'; a restore returns this branch with every version` |
| studio, status line | `Exported the song with 3 versions into one verified portable archive (81920 bytes; left out: stored AI transcripts, the records of AI exchanges, and AI drafts that were refused or not accepted). The open song is unchanged.` and, when copies are missing, ` Also left out: ...` with the sentence above |
| refused export | `the song's database has 5000000000 bytes and an import accepts at most 4294967295; the archive was not made` (also `the asset 'x.wav'`, `the archive's list of contents`) |
| refused export | `the archive was not made, because an import would refuse it: ...` |
| `check-archive`, first line | `the archive holds the whole song, but 6 branches can only be read with this program: 'b01', 'b02', ...` |
| `check-archive`, first line, no readable copies at all | `the archive holds the whole song, but it can only be read with this program` |
| `check-archive`, not shown | `that these branches can be read without this program: 'b01', 'b02', ...` |

## Project Structure

```text
include/midigenesis/workspace/archive_limits.h                                  # new
include/midigenesis/workspace/{archive,archive_import,archive_renders}.h
src/workspace/{archive,archive_import,archive_renders,archive_check}.cpp
src/cli_ws/ws_cli.cpp  src/cli/studio/studio_album_export.cpp  src/gui/mainwindow.cpp
docs/cli/README.md  docs/guides/ai-composer.md
tests/core/r6_archive/  tests/workspace_qt/test_ws_cli_backup.cpp  tests/gui/test_studio_backup.cpp
```

## Complexity Tracking

None.
