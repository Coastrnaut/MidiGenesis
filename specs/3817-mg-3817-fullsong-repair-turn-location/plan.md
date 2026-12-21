# Implementation Plan: Full-song repair turn names the failing place

**Branch**: `feat/g-fullsong-repair` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3817-mg-3817-fullsong-repair-turn-location/spec.md`

## Summary

The window loop builds the repair turn in one function for all arms. With the new option on, it also passes that function one line
per issue. A third formatter makes the lines: the MG-3820 line, uncut, plus the window's place where the entry's own is
incomplete. The option goes from the command line to the workflow, the result and the resume settings.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free) for the formatter and the loop; the full-song harness (Qt Core) for the option and record

**Storage**: `result.json` of a harness run; the checkpoint settings

**Testing**: CTest through `mg_qt_tests fsd_same_call` with scripted answers

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI and test harness

**Performance Goals**: at most 64 lines a repair turn (the check keeps at most 64 issues)

**Constraints**: mg_core links no Qt; the privacy layer, both existing issue texts and their hashes are unchanged; no model call

**Scale/Scope**: one formatter, one option, one record field pair, one test

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: a pure function in the Qt-free core. PASS.
- **III Safe optional integrations**: consent, budget and provider choice untouched; the price estimate covers the longer turn. PASS.
- **IV MIDI correctness**: notes and validation outcomes untouched. PASS.
- **V Proportionate, honest verification**: the ledger criterion has its planted fault; nothing is ticked before it ran. PASS.
- **VI No unsupported claims**: no claim that places improve songs. PASS.
- **VII Privacy**: track names go through the existing alias step; the wrong notes are not repeated. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3817-mg-3817-fullsong-repair-turn-location/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/repair-turn.md
|-- checklists/requirements.md, checklists/repair-text.md
`-- evidence/planted.md   (written when the planted fault has run)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/result_ingestion.h     WindowPlace, formatRepairIssueLines, its hash
src/orchestration/result_ingestion.cpp                   the formatter; the place function says whether it is complete
include/midigenesis/orchestration/full_song_workflow.h   the option, DraftCheck::issues, windowRequestText's lines
src/orchestration/full_song_workflow.cpp                 the repair turn
tests/tools/real_validation.cpp                          option, result, resume settings, dry-run price
tests/qt/fs/fsd_same_call.cpp                            repairTurnLocation
tests/qt/CMakeLists.txt                                  the test name
```

**Structure Decision**: extend the files MG-1144 and MG-3820 already changed; no new source file.
