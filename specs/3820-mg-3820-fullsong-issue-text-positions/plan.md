# Implementation Plan: Full-song validation feedback names the musical position of each issue

**Branch**: `feat/g-unblock-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3820-mg-3820-fullsong-issue-text-positions/spec.md`

## Summary

MG-1144's shared check gives sorted, cut issue lines. A second shared formatter takes the same lines and adds the position of
each entry, read from the draft just checked. Arm P+ and `window_check_draft` both use it. The MG-1144 formatter and its frozen
hash stay. The record holds the hash of the text in use beside the old one, and pinning and resume compare the text in use.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: mg_core (Qt-free) for the formatter; the full-song harness (Qt Core) for the tool and the record

**Storage**: `result.json` of a harness run; the checkpoint settings

**Testing**: CTest through `mg_qt_tests fsd_same_call` (scripted mock provider) and `core.full_song_standalone`

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application plus CLI and test harness

**Performance Goals**: at most 20 positions a check; no measurable cost

**Constraints**: mg_core links no Qt; the privacy layer and the repair turn are unchanged; no model call

**Scale/Scope**: one formatter, two callers, one record function, three tests

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: a pure function in the Qt-free core. PASS.
- **III Safe optional integrations**: consent, budget and provider choice untouched. PASS.
- **IV MIDI correctness**: notes and validation outcomes untouched. PASS.
- **V Proportionate, honest verification**: every ledger criterion has a planted fault; nothing is ticked before it ran. PASS.
- **VI No unsupported claims**: no claim that positions improve songs. PASS.
- **VII Privacy**: the song's track name goes through the existing alias step; no model text is repeated. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3820-mg-3820-fullsong-issue-text-positions/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/issue-text-positions.md
|-- checklists/requirements.md, checklists/study-text.md
`-- evidence/planted.md   (written when the planted faults have run)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/result_ingestion.h   declarations
src/orchestration/result_ingestion.cpp                 formatter with positions, its hash
src/orchestration/full_song_workflow.cpp               the shared check uses it
tests/tools/real_validation.cpp                        window_check_draft, record, pin, resume setting, mock script fsd_check_tool
tests/qt/fs/fsd_same_call.cpp                          positions, positionLimits, textHash
tests/core_standalone/full_song_check.cpp              the hash on the Qt-free side
tests/qt/CMakeLists.txt                                the three tests
```

**Structure Decision**: extend the files MG-1144 already changed; no new source file.

## Complexity Tracking

No violations.
