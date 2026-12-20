# Implementation Plan: Older songs and portable archives open unchanged (MG-1834)

**Branch**: `feat/g008-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1834-mg-1834-song-workspace-operator-interact/spec.md`

## Summary

Proof tests on real SQLite files, no product change unless one fails.
- AC-1: a source song (three versions, a second branch) is written in a current-format file through the workspace
  service. A second file is built at format 1 from the embedded migrations (as MG-352's fixture builder does) and every
  row of the source is copied into it with the columns format 1 has (ATTACH, INSERT ... SELECT per table), then its
  format number set to 1. Opening it with this build migrates it (MG-352); every version's score hash and the default
  SMF bytes of its notes equal the source's. A format number above this build is refused writable and read-only
  (`ws.schema.newer`) with the file hash unchanged. A classic .mgproj fixture read with the core loader and imported
  (MG-333) gives a version with the same notes and SMF bytes. Planted: the comparison reports a mismatch for a version
  whose pitch was changed in memory.
- AC-2: the source song is exported as a portable archive (MG-353) and imported under a different root (MG-354); every
  version's content and score hash and each branch head's SMF bytes are equal. A copy with one byte of the embedded song
  data flipped is refused and leaves no target folder.

## Technical Context

**Language/Version**: C++20, Qt 6 Core/Sql/Test (test only)
**Primary Dependencies**: SqliteWorkspaceStore, migrations() and splitSqlStatements (schema), exportArchive,
importArchiveAsNewWorkspace, readLegacy/importLegacy, compositionToSmf/writeSmf
**Storage**: temporary folders only
**Testing**: `tests/workspace_qt/test_older_song_open.cpp`, CTest `backlog.cap_0329.ac01_open_older_project_later_build`
and `backlog.cap_0329.ac02_open_portable_archive_second_machine` (slot filters), offscreen, RUN_SERIAL
**Target Platform**: Windows x64 of record; Linux and macOS same code
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: under 60 s per test
**Constraints**: no network, no fixture music copied from elsewhere (songs generated in the test)
**Scale/Scope**: 1 test file, 1 CMake registration

## Constitution Check

*GATE: passed before research and again after design.*

- Preserve historical fixture hashes: no stored fixture changes; songs are generated in the test.
- Qt-free core untouched; the test links mg_workspace_qt (Qt Core/Sql) like the other workspace_qt checks.
- No silent changes: the test proves equality or a refusal.

No violation to justify.

## Project Structure

```text
tests/workspace_qt/test_older_song_open.cpp   new (two slots)
tests/workspace_saving.cmake                  registration
```

## Complexity Tracking

None.
