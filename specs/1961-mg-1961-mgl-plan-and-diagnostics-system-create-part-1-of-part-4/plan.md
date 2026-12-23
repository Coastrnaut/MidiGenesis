# Implementation Plan: Staged fix of a refused plan

**Branch**: `feat/r7-g050-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`SongSessionPlanner::stageRefusedFix(attemptId)` reads the refused attempt's kept text, runs `mgl::checkPlan` and
`mgl::attachFixes`, takes the first error diagnostic that carries a fix, applies the fix to a copy with `mgl::applyFix`,
checks the staged text with the same reply checks (to report `passes`), stores the staged text as a Draft blob and records
one `plan.llm.fix_staged` event in one transaction. It returns a `StagedPlanFix`. No revision, branch or attempt status
changes; nothing is sent. The person adopts the staged text with the existing `repairRefused`.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets
**Primary Dependencies**: mg_core (orchestration, mgl editor/fixits, workspace store)
**Storage**: workspace store: one Draft blob and one event per staging
**Testing**: CTest check program in mg_core_tests (`ai.refused_plan_fix_staged`), memory store, scripted mock provider
**Target Platform**: Windows x64 (primary), Linux, macOS
**Project Type**: library
**Performance Goals**: n/a (one local check of a plan of at most 64 KiB)
**Constraints**: no network, no provider, no song change; read-only workspace refused
**Scale/Scope**: one planner call, one event kind, one test

## Constitution Check

- Qt-free core and offline: PASS (mg_core, no provider call).
- Staged proposals, user approval (CLAUDE.md Round 3 rules: tool changes are staged; autonomous work never promotes): PASS, the song changes only through the person's repair.
- Save before display: the staged text and event are stored before the call returns. PASS
- No credentials, no raw transcripts: only the plan text (already kept locally) is stored. PASS

## Project Structure

```text
include/midigenesis/orchestration/llm_song_plan.h   # kLlmPlanFixStagedEvent, StagedPlanFix, stageRefusedFix
src/orchestration/llm_song_plan.cpp                 # implementation
tests/core_standalone/refused_plan_fix_check.cpp    # new check program
tests/refused_plan.cmake                            # ai.refused_plan_fix_staged
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: beside `repairRefused` in the planner, which already owns refused attempts and their kept text.

## Complexity Tracking

None.
