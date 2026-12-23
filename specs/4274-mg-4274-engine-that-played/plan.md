# Implementation Plan: Every reply names the engine that played (MG-4274)

**Branch**: `feat/mg-4274-engine-that-played` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4274-mg-4274-engine-that-played/spec.md`

## Summary

The compiler and the song generator already keep a row for each part that another engine wrote. The callers do not read it. This feature
turns these rows into one small list, `EngineSwap`, and one function writes it into an answer. The edit code keeps only the swaps of the bars it
wrote, the evolution takes them along through crossing and change, and every place of the spec calls the one writer. Without a swap the
writer adds only the number 0. A second writer, for the four pinned results of FR-015, gives the list alone and adds nothing without a swap.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_core only; the tools and commands use it; no new library

**Storage**: the job record of a campaign (`result.json`, `evolve.json`), the run log of `studio auto` and the benchmark report get one
optional field; nothing stored is read differently or rewritten

**Testing**: one new Qt-free check for core and tools, one new CLI script for best of n; planted faults as patches outside the repository

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: core library, tool server and CLI

**Performance Goals**: no extra compile or engine run

**Constraints**: notes, scores and order unchanged; answers without a swap byte for byte the same apart from `engine_swap_count`; saved songs and
pinned results unchanged; Qt-free core

**Scale/Scope**: about 20 source files with a few lines each, 2 new source files, 2 new tests

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: the list and its writer are in the generators part of the core. PASS
- II and III, offline by default, safe integrations: no connection, no provider, no new right for a tool. PASS
- V, proportionate and honest verification: one test for each place, on the way a person uses it; planted faults. PASS
- VI, no unsupported claims: this feature makes a false success message true. PASS
- VII, privacy: only names of parts, sections and engines of the song itself. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4274-mg-4274-engine-that-played/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/engine-swaps.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/engine_swap.h, src/generators/engine_swap.cpp   the list, its sentence, its writer, writing over bars
include/midigenesis/generators/song.h, src/generators/song.cpp                 bars of a fallback; the report's engine that played
include/midigenesis/mgl/compiler.h, src/mgl/compiler.cpp                       bars and reason of a row; the list of a compile
include/midigenesis/mgl/transaction.h, src/mgl/transaction.cpp                 the swaps of the bars an edit wrote
include/midigenesis/orchestration/workbench.h, src/orchestration/workbench.cpp the swaps of a loaded plan
include/midigenesis/mcp/workspace.h, src/mcp/workspace.cpp                     kept with project, song, proposal and candidate
include/midigenesis/orchestration/full_song_workflow.h, durable_critique.h, src/orchestration/ (same names) the whole-song draft and its review
src/mcp/tools/tool_support.h, song_workspace_tools, workspace_tools, edit_tools, generator_tools, rhythm_tools, authoring_tools, evolution_tools (.cpp)
src/cli/studio/studio_auto.cpp                                                 best of n
include/midigenesis/evolution/evolution.h, src/evolution/evolution.cpp, campaign.cpp, staged_campaign.cpp
include/midigenesis/evolution/comparative_benchmark.h, src/evolution/comparative_benchmark.cpp, lab_commands.cpp
tests/core_standalone/engine_that_played_check.cpp, tests/cli/auto_engine_swaps.cmake
tests/fixtures/mcp/interop/tools.catalog.txt                                   renewed by its own command after a build
```

**Structure Decision**: the type belongs to the generators, because the song generator needs it and may not know the plan language.

## Complexity Tracking

No departure from the constitution.
