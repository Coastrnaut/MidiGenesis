# Implementation Plan: Pipeline report names dropped additions outside the applied region (MG-2543)

**Branch**: `feat/g-transport` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2543-mg-2543-extends-mg-498-before-after-note-diff/spec.md`

## Summary

`gen::applyPipeline` already skips layer notes whose onset is outside `[startBar, startBar + bars)` and counts them
(`ApplyOutputReport::dropped`). This feature keeps that behaviour byte for byte and additionally records each dropped
note (onset tick, pitch, side) and the four lengths (layer end, written end, region start and end) in the same report.
A new Qt-free function `gen::applyReportText` turns one output's report into readable lines; `midigenesis pipeline`
prints them after each existing `output ...` line.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core only (generators, core time map, theory pitch names)
**Storage**: N/A (report only)
**Testing**: QtTest unit `tests/unit/test_pipeline_dropped_additions.cpp` (mg_qt_tests, test-only Qt), CTest alias
`backlog.r8_270.ac01`; existing `core.pipeline*` checks unchanged
**Target Platform**: Windows x64 of record; Linux and macOS dev
**Project Type**: desktop app + CLI over a Qt-free core library
**Performance Goals**: report cost linear in layer notes (<= 4096 per layer by the pipeline bound)
**Constraints**: written song and existing lines byte-identical; mg_core Qt-free; offline
**Scale/Scope**: about 80 lines of core code, 10 lines of CLI, one test file

## Constitution Check

- I Native toolchains: plain C++20, no new dependency. Pass.
- II Offline, deterministic core: pure function of the song and pipeline result; deterministic order. Pass.
- III Modular engines: no engine change; report only. Pass.
- IV Verified MIDI correctness: what is written is unchanged; test compares the written notes before and after. Pass.
- V Proportionate verification: one focused QtTest plus the existing pipeline checks. Pass.
- VI Honest claims: the report states counts and positions, no quality judgement. Pass.
- VII Provenance/privacy: no data leaves the machine. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2543-mg-2543-extends-mg-498-before-after-note-diff/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/pipeline-apply-report.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/pipeline.h   DroppedAddition, ApplyOutputReport fields, applyReportText
src/generators/pipeline.cpp                 fill the fields in applyPipeline; applyReportText
src/cli/main.cpp                            cmdPipeline prints applyReportText after each output line
tests/unit/test_pipeline_dropped_additions.cpp   new QtTest (planted sequence fixture)
tests/qt/CMakeLists.txt                     backlog.r8_270.ac01 alias
docs/user/ (pipeline reference, if present) one paragraph on the new lines
```

**Structure Decision**: extend the existing MG-254 report struct rather than a new module; the text function sits
beside `pipelineResultJson`.

## Complexity Tracking

None.
