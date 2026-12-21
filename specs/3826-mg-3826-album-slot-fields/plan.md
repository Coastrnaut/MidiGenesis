# Implementation Plan: Album slot fields

**Branch**: `feat/g-album-stage` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3826-mg-3826-album-slot-fields/spec.md`

## Summary

A track entry of `mg.album/1` gets six optional fields, written only when stated. The album's own validation checks their values. One
new core file compares each stated field with the song. `studio album check` shows the result when an album states a field.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free): album schema, form templates, motif search

**Storage**: the album document of the workspace; no new table or event

**Testing**: CTest through `mg_core_tests`, core functions and the studio command on a song in memory

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library plus one existing command

**Performance Goals**: an album has at most 16 songs; the check adds well under a second

**Constraints**: no Qt, no network; albums without the fields keep bytes and answers

**Scale/Scope**: six fields, one new source file, one test program

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: pure functions of album and song. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: notes are only read. PASS.
- **V Proportionate, honest verification**: one named test; the planted fault is run before a task is ticked. PASS.
- **VI No unsupported claims**: brightness is named a stand-in with uncalibrated limits; the report is no quality judgement. PASS.
- **VII Privacy and provenance**: no new data leaves the project. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3826-mg-3826-album-slot-fields/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/album-slot-fields.md
`-- checklists/requirements.md, checklists/fields.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album.h, src/composer/album.cpp   the six optional fields of a track, stored and read
include/midigenesis/composer/album_slots.h                     values, rules and report of the slot fields
src/composer/album_slots.cpp                                   the same
src/cli/studio/studio_album_export.cpp                         `album check` shows the report
tests/cli/studio/reports/album_slot_fields_check.cpp           the test
docs/cli/README.md                                             one section
```

**Structure Decision**: rules and report are in one new file, so album.cpp grows by the reading and writing only.
