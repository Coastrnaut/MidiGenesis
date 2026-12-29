# Implementation Plan: Approving an AI plan keeps the edits that the person saved

**Branch**: `feat/mg-3985-saved-plan-approval` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/3985-mg-3985-approve-plan-keeps-saved-edits/spec.md`

## Summary

The review source in `studio_shell.cpp` returns nothing as soon as the Plan editor holds a stored plan, and
`AiSongFlow::approvePlan` then takes the AI's draft. The editor now remembers which AI plan (attempt id) its content comes
from. Save stores that id in the plan's first revision. The review source answers with the draft and a line, or with a
reason to stop. When the review step opens, the editor keeps its content or shows the plan saved last for that AI plan.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (window only); `mg_core` stays free of Qt

**Storage**: the song workspace's append-only events (`plan.revision`), one new optional field

**Testing**: CTest; Qt Test through the offscreen window with a scripted provider; one core check

**Target Platform**: Windows x64 (primary), Linux x64, macOS arm64

**Project Type**: desktop app

**Performance Goals**: the line follows typing without a noticeable delay; it reads only the form, never the store

**Constraints**: no request and no stored record on a stopped approval; stored bytes of other plans unchanged

**Scale/Scope**: one panel, one flow, one record field

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, deterministic core | the core change is one optional field; no network | pass |
| III Safe optional integrations | no silent fallback; a stopped approval sends nothing | pass |
| IV Verified MIDI correctness | the song's text is still made by `generationPlanText` | pass |
| V Proportionate verification | each acceptance point has a test and a planted fault | pass |
| VI Honest quality | the line names the plan that is used | pass |
| VII Provenance and privacy | the record gains an id only | pass |
| Studio 2.0 | append-only history; the person's saved edits are never replaced | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-002 | `src/orchestration/plan_editing.cpp` `appendRevision`, `save`, `createAlternative`, `foldPlans`; `include/midigenesis/orchestration/plan_editing.h` | optional `aiPlan` in the first revision of a plan; `PlanRecord::aiPlan` |
| FR-001, FR-003, FR-004 | `src/gui/plan_editor_panel.{h,cpp}` | the panel keeps the attempt id, the draft as it was after filling, and the state of the stored plan |
| FR-005, FR-008, FR-010 | same, `reviewFor(attempt)` | returns `ReviewedPlan{draft, line, refusal}` |
| FR-006 | same, `openAiPlan(attempt, draft)`; called by the `planReady` handler and by the panel's factory in `studio_shell.cpp` | keep, or open the plan saved last, or fill |
| FR-007 | `openAiDraft(attempt, draft)`; the `editPlanRequested` handler in `studio_shell.cpp`; `PlanCardPanel::showsProposedPlan()` | a card with the AI plan in review opens the stored draft |
| FR-009, FR-011 | `src/gui/ai_song_flow.cpp` `reviewLine()`, `approvePlan()`; label `aiSongReviewLine` in the panel | the line; the stop comes before the conflict rule, the lock check and every write |
| FR-012 | `docs/guides/ai-composer.md`, step S1 | the rule and the ways on |

## Project Structure

### Documentation (this feature)

```text
specs/3985-mg-3985-approve-plan-keeps-saved-edits/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/review-line.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/plan_editing.h
src/orchestration/plan_editing.cpp
src/gui/plan_editor_panel.{h,cpp}, plan_card_panel.{h,cpp}, ai_song_flow.{h,cpp}, studio_shell.cpp
tests/core_standalone/plan_ai_source_check.cpp
tests/gui/test_ai_song_flow_saved_edit.cpp
docs/guides/ai-composer.md
```

**Structure Decision**: The existing folders are used; no new library or target.

## Complexity Tracking

No violations.
