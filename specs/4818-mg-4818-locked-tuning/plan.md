# Implementation Plan: A plan never retunes locked music

**Branch**: `feat/mg-4818-song-data-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4818-mg-4818-locked-tuning/spec.md`

## Summary

The shared lock rule gets one more key, `tuning`, when the shifts of `mgl.tuning` differ and pitched music is locked. Every
route already asks that rule, so every route refuses. The compiler keeps the tuning of its base when the plan has no `TUNING`
and adds the note `mgl.compile.tuning_kept`; each route shows it.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new; Qt 6 only in the two window panels

**Storage**: none new (`mgl.tuning` in the song's metadata, MG-1424)

**Testing**: CTest: one Qt-free check program, the plan editor test, the workspace merge

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application, command-line programs and a Qt-free core

**Performance Goals**: songs without a tuning on both sides cost two map lookups per check

**Constraints**: songs without a tuning keep every byte and hash; `mg_core` stays Qt-free

**Scale/Scope**: 1 rule, 1 compiler branch, 6 routes that show the note

## Constitution Check

- I, II: portable C++; deterministic; no network. Pass.
- IV: the test reads the exported MIDI with a reader of its own (bends and key-tuning messages). Pass.
- V: planted fault for the rule and for the kept tuning. Pass.
- VI, VII: no claims about quality, no private data. Pass.
- Studio 2.0: locks are asked before every change by the one rule. Pass. Re-checked after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4818-mg-4818-locked-tuning/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/locked-tuning.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/midi/tuning_table.h, src/midi/tuning_table.cpp   sameTuning, tuningName
src/orchestration/state.cpp                                          key "tuning" in lockViolations
src/orchestration/lock_check.cpp                                     its words, in every refusal
src/workspace/lock_rule.cpp, envelope.cpp, workbench_bridge.cpp, request_journal.cpp, selective_merge.cpp, merge_conflicts.cpp,
src/orchestration/full_song_workflow.cpp                             the same words in the refusals of a song folder
src/mgl/compiler.cpp, src/mgl/diagnostic_registry.cpp                the kept tuning and its note
src/gui/mgl_editor.cpp, src/gui/composer_workbench.cpp, src/gui/document.cpp
src/cli/studio/studio_plan.cpp, src/mcp/tools/tool_support.h         the note in each answer (CLI prints every note)
tests/core_standalone/mg4818_locked_tuning_check.cpp, tests/gui/test_mgl_editor.cpp
```

**Structure Decision**: the rule stays in `lockViolations`; no route gets a check of its own.

## Complexity Tracking

No violations.
