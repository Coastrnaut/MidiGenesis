# Implementation Plan: Reference licence declarations saved and exported with the song

**Branch**: `feat/g007-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A reference licence declaration (reference, licence, declared by, source address, date) is a record kept in the song's
own metadata under one key, `reference_licences`, as a JSON array text. Everything that already carries the song's
metadata (workspace versions, .mgproj, composition JSON, the portable archive, the bundle's composition.json) then
carries it with no format change. A workspace function records one declaration as one validated person commit; the
`midigenesis_ws reference` command lists and adds; the bundle manifest lists the declarations as `referenceLicences`.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new (core JSON, workspace service)
**Storage**: the song's metadata map (part of every stored version)
**Testing**: one Qt-free core check (mg_core_tests) registered as `backlog.cap_0229.ac02_licence_declaration_persisted`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library + command line
**Performance Goals**: n/a (at most 64 small records)
**Constraints**: mg_core stays Qt-free; offline (the address is never fetched); songs without declarations keep their bytes
**Scale/Scope**: about 300 lines of code and one test

## Constitution Check

- Qt-free core (Principle I/II): the record and the workspace function live in mg_core with no Qt. PASS
- Single durable Song Workspace Service: the declaration is stored only through `WorkspaceService::commit` with the
  read version's token (stale refused, atomic). PASS
- Offline default: no network; the address is text only. PASS
- Preserve old .mgproj import/export: the format is unchanged; a key in the existing metadata map. PASS
- Locks: a metadata-only change touches no locked material; the plan state is preserved (music unchanged). PASS

## Project Structure

### Documentation (this feature)

```text
specs/1637-mg-1637-song-workspace-musician-persist-part-2-of-2-part-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/reference-command.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/reference_licence.h      record, validation, read/write on a Composition, JSON
src/core/reference_licence.cpp
include/midigenesis/workspace/reference_licence.h  declareReferenceLicence (one person commit)
src/workspace/reference_licence.cpp
src/export/package.cpp                            manifest "referenceLicences" (only when present)
src/cli_ws/ws_cli.cpp                             `reference DIR [--branch B] [--add --reference ... --base TOKEN]`
tests/core_standalone/licence_declaration_check.cpp
tests/workspace/CMakeLists.txt                    registration
docs/cli/README.md                                command table row
```

**Structure Decision**: the record sits in core (export and workspace both read it, and export must not depend on the
workspace); the commit function sits in workspace.

## Complexity Tracking

None.
