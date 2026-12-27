# Implementation Plan: A plan edit of the key or a section name is used in full, or refused with a reason

**Branch**: `feat/mg-3986-plan-edit-key-sections` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: `specs/3986-mg-3986-plan-edit-key-and-section-details/spec.md`

## Summary

One function reads a key text for a plan, and one matches the edited rows with the sections of the AI's plan. Both are in the Qt-free part of
the AI song flow, so the window and `studio song create` behave the same. A row remembers the name its section has in the AI's plan, but
only if the person renamed it.

## Technical Context

**Language/Version**: C++20, CMake; Qt 6 Widgets for the plan editor and the flow panel

**Primary Dependencies**: the key reader for prompts (`ai::statedKeysInPrompt`), the scale list (`theory::findScale`), the plan's text writer
and checker (`mgl::formatText`, `mgl::checkPlan`)

**Storage**: the stored plan (`mg.plan.draft/1`) gets one optional field for a section, `from`; a plan without a rename keeps its bytes

**Testing**: CTest with made-up plans, the built-in planner and scripted stand-ins; Qt tests run offscreen

**Target Platform**: Windows x64; also builds on Linux and macOS

**Project Type**: desktop app and command line tool with a shared core

**Performance Goals**: none; the work is a few passes over at most 64 sections

**Constraints**: the generated text of an unedited plan stays byte for byte; the plan language and its grammar don't change

**Scale/Scope**: 2 functions, 1 stored field, 2 readers of the key (window, brief file)

## Constitution Check

- Core stays Qt-free: both functions are in `src/orchestration` and `src/composer`. Pass.
- One durable song: a plan is stored and adopted as before; a refusal comes before anything is stored. Pass.
- Offline by default: nothing here contacts an AI, and the key of a brief file is read before a plan is asked for. Pass.
- Old data: plans stored before this change are read and generated as before. An older program can't check a plan with the new field; the
  spec says so. Pass, documented.
- No silent change: every edit that can't be used is refused with a reason. This is the purpose of the feature. Pass.
- Checked again after the design: no change.

## Design

1. **Key** (`planKeyFromText` in `orchestration/plan_editing`): first `TONIC MODE` with a mode of the scale list, as today; then the reader for prompts,
   which must cover the whole text; else the refusal `composer.flow.key`. The result is spelled as the person spelled it (`Gb` stays `Gb`).
2. **Rows and sections** (`generationPlanText`): a row with `from` takes that section; then a row without it takes the section with its name if no
   other row has it; all others are new. One row for each section, first come first served.
3. **Tracks**: in one pass, every section name in a track's list and in its settings is replaced by the new name of the row that has the section.
   If a removed section's name was given to another section, and a track still names the removed one, the plan is refused.
4. **Names**: two rows with the same name (capitals don't matter, as in the plan check), an empty name, and a name that isn't an identifier of
   the plan language are refused with `composer.flow.section` before the text is written.
5. **Plan editor**: each row keeps the name in the AI's plan beside its cell. Moving takes the cell with it. A new row has none. When a stored
   plan is loaded, a new row that has the old name of a renamed section is marked as new, so a later rename can't take the wrong details.
6. **Reopen**: when the approved plan's text can't be made, the flow's note shows the reason.
7. **Brief file** (`readBriefFile`): the key is read with the same function before the strict reader. If the strict reader doesn't know the way
   it is written, it gets the plain form. The file's own text stays in the brief that is sent and stored.
8. **Report on brief and plan** (`planTranslation`): the key of the brief is read with the same function and compared by pitch and mode, so
   `Gb` and `F#` major are the same. A text that is no key is compared as text. For this the function moved from the composer down to the
   plan code; its name and its message stay.

## Project Structure

### Documentation (this feature)

```text
specs/3986-mg-3986-plan-edit-key-and-section-details/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/plan-edits.md
`-- checklists/requirements.md, edits.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/ai_song_flow.h        allowedSectionName
include/midigenesis/orchestration/plan_editing.h   planKeyFromText, PlanSection::from
src/composer/ai_song_flow.cpp                      rows, tracks
src/orchestration/plan_editing.cpp                 key, stored field, text limits
src/orchestration/plan_report.cpp                  the key in the report on brief and plan
src/gui/plan_editor_panel.cpp                      origin of a row, name of a new row
src/gui/ai_song_flow.cpp                           note when the approved plan's text can't be made
src/cli/studio/studio_song.cpp                     key of the brief file
tests/core_standalone/plan_edit_check.cpp          ai.plan_edit_key, ai.plan_edit_section
tests/cli/studio/song/brief_key_check.cpp          ai.brief_key_text
tests/gui/test_plan_editor_panel.cpp, tests/gui/test_ai_song_flow.cpp
docs/guides/ai-composer.md, docs/cli/README.md
```

**Structure Decision**: the shared core holds the rules; the window and the command only call it.

## Complexity Tracking

No violations.
