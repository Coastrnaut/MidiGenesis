# Implementation Plan: Album stage planted cases

**Branch**: `feat/g-album-stage` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3824-mg-3824-album-stage-planted-cases/spec.md`

## Summary

A folder with one small album, ten songs in MGL and one index. The test builds the version 2 record of every case, judges it with a
short checker that reads the record alone, and compares label and place with the index.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free)

**Storage**: text fixtures in the repository

**Testing**: CTest through `mg_core_tests`

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: fixtures and one test program; no product change

**Performance Goals**: the test ends within seconds

**Constraints**: no Qt, no network, synthetic songs only

**Scale/Scope**: 14 cases, 4 songs of 8 bars each

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: songs are compiled text, no random draw. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: no change to notes or export. PASS.
- **V Proportionate, honest verification**: one named test; the planted fault runs in it for all 14 cases. PASS.
- **VI No unsupported claims**: the cases check a checker, they say nothing about songs. PASS.
- **VII Privacy and provenance**: made for this set, sha256 for every file. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3824-mg-3824-album-stage-planted-cases/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
`-- checklists/requirements.md, checklists/cases.md
```

### Source Code (repository root)

```text
tests/fixtures/album_stage/planted/cases.json    the index
tests/fixtures/album_stage/planted/album.json    the album all cases use
tests/fixtures/album_stage/planted/*.mgl         four songs and the changed songs
tests/core_standalone/album_stage_cases_check.cpp  checker and test
tests/core/CMakeLists.txt                        registration
```

**Structure Decision**: the set lives beside MG-1161's record fixture; the test beside MG-1161's test.
