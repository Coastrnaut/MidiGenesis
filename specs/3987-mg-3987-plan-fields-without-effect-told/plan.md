# Implementation Plan: Changes in the Plan editor that this song will not use are named

**Branch**: `feat/mg-3985-saved-plan-approval` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3987-mg-3987-plan-fields-without-effect-told/spec.md`

## Summary

`composer::generationPlanText` makes the song's plan text from the name, key, tempo, metre and sections of the reviewed draft and
reads nothing else. A list beside it names the fields that it doesn't read, and a function returns those that differ between two
drafts. The Plan editor remembers what it returned right after it was filled from the AI plan in review and compares its present
content with that. The Compose with AI page shows the result as its own line under the line of MG-3985.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (window only); `mg_core` stays free of Qt

**Storage**: none; the measure is made again from the stored proposal when it comes into review

**Testing**: CTest; Qt Test through the offscreen window with a scripted provider; one core check

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: desktop app

**Performance Goals**: the line follows typing; it reads the form only, never the store

**Constraints**: nothing that is approved, stored or sent changes

**Scale/Scope**: one list, one comparison, one line

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, deterministic core | the comparison is a pure function of two drafts | pass |
| III Safe optional integrations | the line stands before the paid step; no new request | pass |
| IV Verified MIDI correctness | no change to the song's text | pass |
| V Proportionate verification | each acceptance point has a test and a planted fault | pass |
| VI Honest quality | the page says what the song will not have | pass |
| VII Provenance and privacy | the line names fields, never their content | pass |
| Studio 2.0 | the editor's content stays; read-only line | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-003 | `include/midigenesis/composer/ai_song_flow.h`, `src/composer/ai_song_flow.cpp` | `planFieldsWithoutEffect()` (keys of the stored form) and `changedWithoutEffect(from, now)`, beside `generationPlanText` |
| FR-003, FR-004 | `src/gui/plan_editor_panel.{h,cpp}` | `openAiPlan` and `openAiDraft` first fill the form with the AI's draft, keep what it returns together with the attempt's id, and put the content back |
| FR-002, FR-005, FR-007 | `src/gui/plan_editor_panel.cpp` `reviewFor`; `ReviewedPlan::unused` | the sentence, empty when approval stops |
| FR-006, FR-007, FR-008 | `src/gui/ai_song_flow.{h,cpp}` | `unusedLine()` and the label `aiSongUnusedLine`, refreshed with the review line |
| FR-009 | `tests/core_standalone/plan_field_table_check.cpp` | walk over the stored form |
| FR-010 | `docs/guides/ai-composer.md`, step S1 | which fields act |

## Project Structure

### Documentation (this feature)

```text
specs/3987-mg-3987-plan-fields-without-effect-told/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/unused-fields.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/composer/ai_song_flow.h
src/composer/ai_song_flow.cpp
src/gui/plan_editor_panel.{h,cpp}, ai_song_flow.{h,cpp}
tests/core_standalone/plan_field_table_check.cpp
tests/gui/test_plan_edit_unused_fields.cpp
docs/guides/ai-composer.md
```

**Structure Decision**: The existing folders are used; no new library or target.

## Complexity Tracking

No violations.
