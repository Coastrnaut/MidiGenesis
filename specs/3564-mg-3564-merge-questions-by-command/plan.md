# Implementation Plan: Every question of the merge window has a command option

**Branch**: `feat/mg-3562-3564-merge` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3564-mg-3564-merge-questions-by-command/spec.md`

## Summary

The shared merge action (`runMergeAction`, used by both command lines) takes the window's answers: a scope (one track, or a bar range turned into ticks with the target's time map, chords and sections included as in the window) and the answers to the conflicts (named keys plus an optional choice for every other conflict). After staging, it builds one resolution per conflict and applies them with the same `resolveConflicts` the window uses; the report gains `answered`. Two small parsers (`parseMergeBars`, `parseMergeAnswers`) are shared by `studio branch merge` (`--track`, `--bars`, `--answers`) and `midigenesis_ws merge` (the same three options). Without the options nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new
**Storage**: as today (a merge version)
**Testing**: new cases in `tests/cli/studio/branch/studio_branch_core_check.cpp` (in-memory workspaces, studio family) and `tests/cli/studio/branch/test_r6_studio_branch.cpp` (SQLite projects, both command lines in process)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: command lines over the Qt-free workspace core
**Constraints**: Qt-free core (merge_action); refused cases write nothing; no prompt (answers are parameters); exit codes as today
**Scale/Scope**: include/midigenesis/workspace/merge_action.h, src/workspace/merge_action.cpp, src/cli/studio/studio_branch.cpp, src/cli_ws/ws_cli.cpp, two test files, the generated CLI reference if a test compares it

## Constitution Check

- I. Native toolchains: C++ and CMake. Pass.
- II. Deterministic, Qt-free core: parsing and resolution in mg_core; answers are parameters, never prompts. Pass.
- V. Proportionate verification: one case per window question. Pass.
- Studio 2.0 human control: the person's answers are the window's three choices; locks and the plan keep their "keep current only" rule; a merge is stored only with the reviewed base revision or token, as today. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3564-mg-3564-merge-questions-by-command/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/merge-options.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/merge_action.h   # MergeActionRequest: track, bars, answers; parseMergeBars, parseMergeAnswers
src/workspace/merge_action.cpp                 # scope, resolution, report `answered`
src/cli/studio/studio_branch.cpp               # --track, --bars, --answers on `studio branch merge`
src/cli_ws/ws_cli.cpp                          # the same on `midigenesis_ws merge`
tests/cli/studio/branch/studio_branch_core_check.cpp
tests/cli/studio/branch/test_r6_studio_branch.cpp
```

**Structure Decision**: the answers go into the one shared action, so both command lines (and any later door) behave the same.

## Complexity Tracking

No violations.
