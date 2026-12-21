# Implementation Plan: Album stage command

**Branch**: `feat/g-album-stage` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3823-mg-3823-album-stage-command/spec.md`

## Summary

The record gets a second version with titles, hook fingerprints and the key result. One table in the core explains every field; the
command's help and the command catalogue both print it. The command reads the album from the store, builds the record and writes
its canonical text. The holdout check runs before a project or song file is opened.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free) for the record; mg_studio_cli for the command

**Storage**: none new; the record is an output file

**Testing**: CTest through `mg_core_tests`, the studio command in process on a song in memory

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library plus command line program

**Performance Goals**: an album has at most 16 songs; a record takes seconds at most

**Constraints**: no Qt, no network, read-only on the album; the first record version keeps its bytes

**Scale/Scope**: one record version, one command, one test program

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: pure functions; the same album and program give the same bytes. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: notes are only read. PASS.
- **V Proportionate, honest verification**: one named test, both planted faults run before a task is ticked. PASS.
- **VI No unsupported claims**: declared and realised facts; the help says so. PASS.
- **VII Privacy and provenance**: the record names the program by sha256; a holdout path is refused by name. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3823-mg-3823-album-stage-command/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/album-stage-command.md
`-- checklists/requirements.md, checklists/record.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album_stage.h     version 2, addStageFacts, stageRecordFields
src/composer/album_stage.cpp                   the same
include/midigenesis/composer/album_metrics.h   motifNotes: a bible motif as notes (moved from the command helper)
src/cli/studio/studio_album_stage.cpp          the command
src/cli/studio/studio_core.h, studio_core.cpp  CommandRow: long help and the holdout check before opening
tests/cli/studio/reports/album_stage_command_check.cpp   the test
```

**Structure Decision**: the record stays in one file. The command is one file, like the other album commands.
