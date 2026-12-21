# Implementation Plan: Full-song record separates generator output from explicit tool selections

**Branch**: `feat/g-fullsong-repair` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3819-mg-3819-fullsong-record-tool-selections/spec.md`

## Summary

The window loop wraps the tools of a window so that each call's input and result is read for notes, in call order. When an answer
is accepted, a pure function puts each of its notes in one group by its first appearance. The harness writes the groups into the
study block of `result.json`.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free) for reading notes and the loop; the full-song harness (Qt Core) for the record

**Storage**: `result.json`, block `fsd`

**Testing**: CTest through `mg_qt_tests fsd_same_call` with a scripted model and the real generator tool

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI and test harness

**Performance Goals**: one pass over each tool result; at most 32 turns of 8 calls a window attempt

**Constraints**: mg_core links no Qt; tool lists, tool results and requests are unchanged; no model call

**Scale/Scope**: one note reader, one grouping function, one record field, one test

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: pure functions in the Qt-free core; origins depend on call order only. PASS.
- **III Safe optional integrations**: the study's tool sets are unchanged; only a scripted test offers a generator. PASS.
- **IV MIDI correctness**: notes are only read. PASS.
- **V Proportionate, honest verification**: the ledger criterion has its planted fault; nothing is ticked before it ran. PASS.
- **VI No unsupported claims**: the record says when not all calls were seen. PASS.
- **VII Privacy**: note numbers and tool names only. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3819-mg-3819-fullsong-record-tool-selections/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/note-origins.md
|-- checklists/requirements.md, checklists/origins.md
`-- evidence/planted.md   (written when the planted fault has run)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/window_answers.h       the seen notes and the grouping
src/orchestration/window_answers.cpp                     reading notes from a call, grouping an answer
include/midigenesis/orchestration/full_song_workflow.h   the window record holds the origins
src/orchestration/full_song_workflow.cpp                 wraps the tools; groups the accepted answer
tests/tools/real_validation.cpp                          the study block; mock script fsd_generator_and_tool with the generator tool
tests/qt/fs/fsd_same_call.cpp                            recordToolSelections
tests/qt/CMakeLists.txt                                  the test name
```

**Structure Decision**: the file MG-3818 adds for window answers holds both functions.
