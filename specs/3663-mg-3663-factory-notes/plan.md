# Implementation Plan: Song factory per-song listening notes (MG-3663)

**Branch**: `feat/mg-3673-factory-next` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free notes renderer (`mg.factory.notes/1`) that reads a song's MG-3659 record (header plus hash-chained events) and produces notes.txt in a fixed, byte-stable layout. Add a `listen` event kind to the record (person authors only). Add `factory notes write|check|show` to the CLI.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (`factory_record` from MG-3659); no new libraries
**Storage**: notes.txt in the song folder, written atomically
**Testing**: `tests/core/test_factory_notes.cpp` (`core.factory_notes`) and `tests/cli/factory_notes.cmake` (`cli.factory_notes`); `core.factory_record` and `cli.factory_record` stay green
**Target Platform**: Windows x64 primary; Linux and macOS through CI
**Project Type**: library + CLI
**Performance Goals**: one song in well under a second
**Constraints**: Qt-free, offline, deterministic (no clock reads), LF line ends, no secrets
**Scale/Scope**: about 250 lines of product code

## Constitution Check

- Qt-free core: the renderer lives in src/orchestration (mg_core). PASS
- No fabricated listening: "not listened to yet" until a person's event exists; tool text has no quality words. PASS
- Offline default: no network. PASS
- Historical fixtures: unchanged; the record schema gains one event kind, and old logs stay valid. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3663-mg-3663-factory-notes/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/notes.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_notes.h   # renderNotes, writeNotes, checkNotes, qualityPhrase
src/orchestration/factory_notes.cpp
src/orchestration/factory_record.cpp                 # listen kind and its data rule
src/cli/factory_cli.cpp                              # factory notes write|check|show
tests/core/test_factory_notes.cpp, tests/core/CMakeLists.txt
tests/cli/factory_notes.cmake, tests/cli/CMakeLists.txt
docs/cli/README.md
```

**Structure Decision**: a new orchestration unit beside factory_record; the CLI is added to the existing factory command.

## Complexity Tracking

None.
