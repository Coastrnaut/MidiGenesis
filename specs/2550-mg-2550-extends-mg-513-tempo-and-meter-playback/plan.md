# Implementation Plan: Separate a steady tempo range from an accelerando (MG-2550)

**Branch**: `feat/g-transport` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2550-mg-2550-extends-mg-513-tempo-and-meter-playback/spec.md`

## Summary

The prompt tempo reader (`ai::compilePrompt`, MG-064) already finds ranges and reduces them to the midpoint. It will
also keep the range's two bounds; when the prompt contains an accelerando word and the first stated tempo is a range,
the constraints get start = low bound and end = high bound. The end tempo travels through the offline plan
(`SongPlan::tempoEnd`, JSON `tempo_end`) into `gen::ComposeRequest::tempoEnd`, and `composeSong` writes one tempo
event per bar, linear from start to end. Nothing changes when no end tempo is present.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (ai prompt compiler and plan, generators song composer, core time map)
**Storage**: plan JSON (optional new key)
**Testing**: new QtTest `tests/unit/test_plan_accelerando.cpp` (mg_qt_tests), alias `backlog.r8_277.ac01`; the
existing `test_ai`, `test_tempo_position` and prompt-tempo tests guard the unchanged paths
**Target Platform**: Windows x64 of record; Linux/macOS dev
**Project Type**: desktop app + CLI over a Qt-free core
**Performance Goals**: N tempo events for N bars (bars <= 2048 per section bound)
**Constraints**: byte-identical outputs without an accelerando; mg_core Qt-free; offline
**Scale/Scope**: ~60 lines across ai.h/ai.cpp, song.h/song.cpp; one test file

## Constitution Check

- I Native toolchains: none added. Pass.
- II Offline deterministic core: pure functions of prompt and seed. Pass.
- III Modular engines: engines untouched (tempo is time-map data; ticks unchanged). Pass.
- IV MIDI correctness: tempo events written through the existing TimeMap; SMF export already writes tempo changes;
  test reads them back. Pass.
- V Proportionate verification: one focused test plus existing suites. Pass.
- VI Honest claims: timing change measured through the tempo map, no listening claim. Pass.
- VII Privacy: offline. Pass.

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/2550-mg-2550-extends-mg-513-tempo-and-meter-playback/
├── plan.md research.md data-model.md quickstart.md
├── contracts/plan-tempo-end.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/ai.h, src/ai/ai.cpp           StatedTempo low/high, ConstraintSet::tempoEnd, SongPlan::tempoEnd,
                                                     compilePrompt, tempoAnnouncement, planTo/FromJson, planFromConstraints,
                                                     requestFromPlan
include/midigenesis/generators/song.h, src/generators/song.cpp   ComposeRequest::tempoEnd, per-bar tempos
tests/unit/test_plan_accelerando.cpp                 new
tests/qt/CMakeLists.txt                              backlog.r8_277.ac01 alias
docs/guides/ai-composer.md                           one sentence in the tempo grammar description (if present)
```

**Structure Decision**: extend the existing tempo path end to end; no new module.

## Complexity Tracking

None.
