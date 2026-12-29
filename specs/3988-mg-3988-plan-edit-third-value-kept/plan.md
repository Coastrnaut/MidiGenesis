# Implementation Plan: A tempo, metre or key typed in the Plan editor is used

**Branch**: `feat/mg-3985-saved-plan-approval` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3988-mg-3988-plan-edit-third-value-kept/spec.md`

## Summary

`AiSongFlow::approvePlan` sets every differing field back to the brief's value and then applies the boxes, so a typed value is
lost. The rule moves into `applyPlanValueDecisions`, which the window, the command line and the adoption share: a value that is
neither the brief's nor the plan's is kept and recorded as `editor_value`. The Plan editor tells the flow which of the three
fields the person changed; the flow sets the box. The line before approval is made from the same decisions as the approval.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (window only); `mg_core` stays free of Qt

**Storage**: the adoption event's `decisions`; one new optional member `value`

**Testing**: CTest; Qt Test through the offscreen window with a scripted provider; one core check

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: desktop app and command line

**Performance Goals**: the box and the line follow typing without a noticeable delay; they read only the form

**Constraints**: entries of `brief_kept` and `plan_accepted` keep their bytes; a stopped approval sends and stores nothing

**Scale/Scope**: one shared rule, one panel signal, one line

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, deterministic core | the rule is a pure function of draft, difference and box | pass |
| III Safe optional integrations | no new request; an unreadable key stops before the send | pass |
| IV Verified MIDI correctness | the song's text is still made by `generationPlanText` | pass |
| V Proportionate verification | each acceptance point has a test and a planted fault | pass |
| VI Honest quality | the line names the value that is used | pass |
| VII Provenance and privacy | the record gains the used value; no new personal text | pass |
| Studio 2.0 | append-only history; old records read as before | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002, FR-003, FR-009, FR-010 | `include/midigenesis/orchestration/llm_song_plan.h`, `src/orchestration/llm_song_plan.cpp` | `applyPlanValueDecisions` decides all three outcomes; `usesPlanValue` compares keys as keys; `PlanValueDecision::value`, written only for `editor_value` |
| FR-001, FR-004 | `src/gui/ai_song_flow.cpp` `approvePlan` | the reset loop goes; the typed key reaches `generationPlanText`, which refuses an unreadable one |
| FR-005, FR-006 | `src/gui/plan_editor_panel.{h,cpp}` signals `valueEdited(field)` and `planOpened()`; `src/gui/ai_song_flow.{h,cpp}` `planValueEdited(field)`, `takeEditorValues()`; `src/gui/studio_shell.cpp` | typing sets or clears the box; a saved plan that is shown can only set it |
| FR-007 | `src/gui/ai_song_flow.cpp` `reviewLine()`, `setUsePlanValue()` | the line is made from the decisions; a click refreshes it |
| FR-008 | `src/gui/ai_song_flow.cpp` `approvePlan` | third status text |
| FR-011 | `src/gui/ai_song_flow.cpp` `refreshChoices` | own literal name for the key's box |
| FR-012 | `docs/guides/ai-composer.md`, step S1 | the rule |

## Project Structure

### Documentation (this feature)

```text
specs/3988-mg-3988-plan-edit-third-value-kept/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/value-decision.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/llm_song_plan.h
src/orchestration/llm_song_plan.cpp
src/gui/plan_editor_panel.{h,cpp}, ai_song_flow.{h,cpp}, studio_shell.cpp
tests/core_standalone/plan_third_value_check.cpp
tests/gui/test_plan_edit_third_value.cpp
docs/guides/ai-composer.md
```

**Structure Decision**: The existing folders are used; no new library or target.

## Complexity Tracking

No violations.
