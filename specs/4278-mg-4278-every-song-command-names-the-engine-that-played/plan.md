# Implementation Plan: Every song command names the engine that played (MG-4278)

**Branch**: `feat/mg-4278-every-caller` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4278-mg-4278-every-song-command-names-the-engine-that-played/spec.md`

## Summary

MG-4274 made one list of swaps and one writer for answers. This feature hands the list through every other caller of the compiler. The window
comes first: one short notice, made from the same list, is added to the message a person reads after a plan is applied, loaded, compared or taken
into a session. Then the plan and song commands, the receipts of edits, the staged changes of the roles, the answers to a model's draft, and
the commands of the lab. One table lists every caller; a CMake test compares it with the source and needs no build. Last, the wording: the
engine stored in a song is called the asked engine.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja); CMake script for the list of callers

**Primary Dependencies**: `gen::EngineSwap` and its writers (MG-4274); Qt Widgets for the window; no new library

**Storage**: the running record of a song flow gets the list and the number when its notes are made; nothing stored is read differently or rewritten

**Testing**: one Qt-free check, one window test (offscreen), one test of commands, one test that scans the source; planted faults as patches outside the repository

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: core library, desktop window, commands, tool server

**Performance Goals**: no extra compile or engine run; every list comes from a compile that is made today

**Constraints**: notes, scores and stored summaries unchanged; answers without a swap byte for byte the same apart from the number 0; answers of
experiments get no number; Qt-free core

**Scale/Scope**: about 35 source files with a few lines each, no new source file in the program, 4 new test files and one table

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: the notice is text made in the generators part of the core; the window only shows it. PASS
- II and III, offline by default, safe integrations: no connection and no new right. A model gets two more fields about its own draft in an answer
  that it asks for; under the statistics-only scope they are made without the song's notes. PASS
- V, proportionate and honest verification: a test for each place, on the way a person uses it; the source scan proves that none is left out. PASS
- VI, no unsupported claims: a false success message becomes true, and the stored engine is called what it is. PASS
- VII, privacy: only names of parts, sections and engines; the reason text, which can hold a pitch, stays out of the statistics-only scope. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4278-mg-4278-every-song-command-names-the-engine-that-played/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/engine-callers.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
generators/engine_swap (.h, .cpp)                         the short notice; the engines of one track in one line; the list without reasons
src/gui/mgl_editor.cpp, document (.h, .cpp), composer_workbench.cpp, composer_session (.h, .cpp)       the window
workspace/plan_bridge (.h, .cpp)                          hands the list of a compiled plan out
orchestration/state, coordinator, specialists/specialist_util, workbench (.h, .cpp)                    staged changes and previews
orchestration/song_tools.cpp                              the answers to a model's draft
orchestration/fix_preview, register_fix (.h, .cpp)        the two fixes
src/cli/studio/studio_plan.cpp, studio_song.cpp, studio_song_attempts (.h, .cpp), studio_album_export.cpp
src/cli/studio/studio_lab.cpp, studio_critique_consistency.cpp; orchestration/critique_iteration, revision_arms; composer/album_bible_arm
src/cli/main.cpp, src/cli/mgl_cli.cpp, src/cli_ws/ws_cli.cpp, export/package, mgl/contrast, mgl/direction_effects
src/qt/library.cpp, src/ai/ai.cpp                         no caller in the program today; the list is there for the next one
src/mcp/tools/inspection_tools.cpp, arrangement_tools.cpp; core/engine_record.h, mgl/engine_coverage   the word "asked"
docs/guides/engines.md
tests/core_standalone/engine_callers_check.cpp, tests/gui/test_engine_swaps_window.cpp, tests/cli/engine_swaps_commands.cmake
tests/mgl/engine_callers.cmake, tests/mgl/engine_callers.txt
```

**Structure Decision**: every place keeps its own answer and takes the list along; no central registry of answers. The table of callers lives
with the tests, because it is a statement about the source and no program reads it.

## Complexity Tracking

No departure from the constitution.
