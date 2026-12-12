# Implementation Plan: Keep the plan value per conflicting field in the AI song flow

**Branch**: `feat/mg-1258-1280-plan` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1280-mg-1280-keep-the-plan-value-per-conflicting-field-in-the-ai-song-flo/spec.md`

## Summary

When the AI song flow shows a plan for review (`AiSongFlow::showOutcome` with a proposal that has brief/plan
divergences), the step panel shows one checkbox per conflicting field ("Use the plan's tempo (plan 92, brief 120)"),
off by default, under the status line. `approvePlan` collects the checked fields, calls the MG-674 core
(`planValueDecisions` + `applyPlanValueDecisions`) on the draft so each checked field takes the plan value and every
other conflicting field keeps the brief value, and adopts with the overload `adoptAndStart(attempt, draft, accept, ...)`
so the decisions are written into the adoption record. The checkboxes are cleared and hidden on any new proposal, on
reset and after adoption. Keyboard reachable (checkboxes in tab order) and named for accessibility.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: mg_gui (AiSongFlow, AiSongFlowPanel), mg_core orchestration (MG-674 decision API)

**Storage**: the song workspace adoption event (`orch.llmplan.adopted`, key `decisions`)

**Testing**: new QTest `test_plan_value_choice` (tests/gui, offscreen, scripted mock provider), regression
`test_ai_song_flow`, `core.ai_song_flow`

**Target Platform**: Windows x64 (of record), Linux/macOS development

**Project Type**: desktop application (Qt Widgets)

**Performance Goals**: none beyond existing UI responsiveness

**Constraints**: offline (mock provider only in tests), no change to the plan prompt (FC-039), core Qt-free

**Scale/Scope**: ai_song_flow.h/.cpp (panel widgets, collection, adoption), 1 QTest, ai_song_flow.cmake (resource lock)

## Constitution Check

- Human control and explicit approval: PASS (plan value only for a field the person ticks; default keeps the brief).
- Offline default, no silent fallback: PASS (no provider path changes).
- Accessibility (keyboard equivalent, non-colour cues): PASS (checkboxes with text and accessible names).
- Qt-free core: PASS (GUI-only change plus existing core API).
- Test-first: PASS (ticked field adopted, unticked kept, no tick -> all kept, decisions recorded).

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1280-mg-1280-keep-the-plan-value-per-conflicting-field-in-the-ai-song-flo/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-value-choice-ui.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/ai_song_flow.h      # panel: choice box + accessors; flow: acceptedPlanValues()
src/gui/ai_song_flow.cpp    # build choices at review, apply decisions at approve, adopt with accept list
tests/gui/test_plan_value_choice.cpp   # QTest test_plan_value_choice (globbed by tests/qt/CMakeLists.txt)
tests/ai_song_flow.cmake    # RESOURCE_LOCK qt-offscreen for test_plan_value_choice
```

**Structure Decision**: keep the UI in the existing step panel; decisions come from the core API shared with the CLI
(MG-1279), so both surfaces record the same decision shape.

## Complexity Tracking

None.
