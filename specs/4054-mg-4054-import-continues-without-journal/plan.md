# Implementation Plan: A project import goes on when its journal holds no complete snapshot (MG-4054)

**Branch**: `fix/recheck-import-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In `midigenesis_ws import` (src/cli_ws/ws_cli.cpp cmdImport), the journal is read after the primary source; a failure
there refuses the whole import (:1035-1038). The change: when a primary source was read and the journal's failure code is
`ws.import.journal` (no complete snapshot, src/workspace/legacy_import.cpp:274), keep `journal` empty and add the warning
"<file name>: the journal holds no complete snapshot; only the project was imported" to the report's warnings. Every other
journal failure, and any failure without a primary source, refuses as today. importLegacy already makes no
`recovered-journal` branch when `journal` is empty.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: none new (mg_ws_cli, mg_core)
**Storage**: the new workspace folder; unchanged on refusal (removeCreated)
**Testing**: tests/workspace_qt/test_ws_cli.cpp, new slot `importTornJournalBesideProject` beside importProjectAndJournal;
it calls mg::wscli::run, the same function src/cli_ws/main.cpp:50 runs for `midigenesis_ws`; registered as
`backlog.mg_4054.ac01_import_continues_without_journal` in tests/workspace_cli.cmake (QT_QPA_PLATFORM=offscreen)
**Target Platform**: Windows x64 (Linux and macOS through CI)
**Project Type**: command line (src/cli_ws)
**Performance Goals**: n/a
**Constraints**: the existing MG-333 test (importProjectAndJournal) is unchanged; MG-333's gated folder is not edited
**Scale/Scope**: about 10 lines of product code in one file plus one doc paragraph

## Constitution Check

- Qt-free core: no change in mg_core; ws_cli is not Qt-linked for this path. PASS.
- Offline: no provider. PASS.
- Durable workspace (Round 3 rules): the import still commits atomically into a new folder; nothing is merged. PASS.
- No silent loss: the journal that holds nothing is named in a warning. PASS.
- Spec Kit: one folder, full workflow. PASS.

## Project Structure

```text
src/cli_ws/ws_cli.cpp                       cmdImport: journal read keeps going on ws.import.journal when a primary exists
tests/workspace_qt/test_ws_cli.cpp          importTornJournalBesideProject (text and --json, journal alone, missing journal)
tests/workspace_cli.cmake                   registration
docs/cli/README.md                          `--journal` paragraph (line ~4138)
```

## Complexity Tracking

None.
