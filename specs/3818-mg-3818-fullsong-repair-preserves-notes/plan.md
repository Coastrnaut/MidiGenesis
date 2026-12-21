# Implementation Plan: Full-song repair reports changes to notes that were correct

**Branch**: `feat/g-fullsong-repair` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3818-mg-3818-fullsong-repair-preserves-notes/spec.md`

## Summary

All arms send every answer through one check function in the window loop. After each check, a pure function compares the answer
with the last readable rejected one and adds the result to the window's record. The harness writes it into the study block of
`result.json`, together with the identity of the song version of every check.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free) for the comparison and the loop; the full-song harness (Qt Core) for the record

**Storage**: `result.json`, block `fsd`

**Testing**: CTest through `mg_qt_tests fsd_same_call` with scripted answers

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI and test harness

**Performance Goals**: an answer has at most 512 entries; the comparison is quadratic in that number at worst

**Constraints**: mg_core links no Qt; requests, checks and accepted notes are unchanged; no model call

**Scale/Scope**: one comparison, two record fields, one test

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: a pure function in the Qt-free core with a fixed matching order. PASS.
- **III Safe optional integrations**: consent, budget and provider choice untouched. PASS.
- **IV MIDI correctness**: notes are only read. PASS.
- **V Proportionate, honest verification**: the ledger criterion has its planted fault; nothing is ticked before it ran. PASS.
- **VI No unsupported claims**: the record says what changed, not whether it is better. PASS.
- **VII Privacy**: entry kinds, numbers and field names only; no track name and no model text. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3818-mg-3818-fullsong-repair-preserves-notes/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/repair-record.md
|-- checklists/requirements.md, checklists/comparison.md
`-- evidence/planted.md   (written when the planted fault has run)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/window_answers.h       the comparison and its result type
src/orchestration/window_answers.cpp                     the comparison
include/midigenesis/orchestration/full_song_workflow.h   the window record holds the comparisons and the song version
src/orchestration/full_song_workflow.cpp                 the loop calls the comparison after each check
tests/tools/real_validation.cpp                          the study block; mock script fsd_repair_changes_note
tests/qt/fs/fsd_same_call.cpp                            repairPreservesNotes
tests/qt/CMakeLists.txt                                  the test name
```

**Structure Decision**: one new source file for reading and comparing window answers. The workflow file is long already, and MG-3819
adds a second function of the same kind there.
