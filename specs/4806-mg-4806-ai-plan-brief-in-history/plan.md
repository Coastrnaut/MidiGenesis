# Implementation Plan: A brief sent to the AI is in the prompt history

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4806-mg-4806-ai-plan-brief-in-history/spec.md`

## Summary

`AiSongFlow::askForPlan` calls `composer::saveForDispatchAndRecord` instead of `saveForDispatch`. The function exists since MG-450 and has no caller. The History tab reads the entries again when it is shown. The limit counts only entries that still hold words.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: `composer/prompt_history`, `AiSongFlow`, `PromptHistoryPanel`

**Storage**: the song folder's prompt history (MG-450), unchanged

**Testing**: QtTest offscreen through the window with a scripted mock

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application

**Performance Goals**: one more row per question

**Constraints**: the request stays byte-identical; MG-4740 and MG-4749 edit the same source file

**Scale/Scope**: three small edits

## Constitution Check

- III Consent and audit: the record comes before the request. Pass.
- V Focused verification: through the window, with a planted fault. Pass.
- VII Privacy: the person can delete the words; the notice about copies stays. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4806-mg-4806-ai-plan-brief-in-history/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/texts.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/ai_song_flow.cpp            # askForPlan
src/gui/prompt_history_panel.h/.cpp # reads again when shown
src/composer/prompt_history.cpp     # the limit; the text of a failed record
tests/gui/test_mg4806_ai_plan_in_history.cpp
```

**Structure Decision**: existing files only, one new test.

## Complexity Tracking

None.
