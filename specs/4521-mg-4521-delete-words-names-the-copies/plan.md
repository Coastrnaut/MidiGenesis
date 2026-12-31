# Implementation Plan: "Delete words" says where the same words remain

**Branch**: `feat/mg-4496-4498-audit` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4521-mg-4521-delete-words-names-the-copies/spec.md`

## Summary

The question, the answer and the guide text of "Delete words" name the copies that stay. Nothing else changes.

## Technical Context

**Language/Version**: C++20, Qt 6 (window part)

**Primary Dependencies**: none new

**Storage**: unchanged

**Testing**: CTest; window test offscreen on a real song folder

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop studio and Qt-free core

**Performance Goals**: none

**Constraints**: the deletion itself stays as it is

**Scale/Scope**: 3 source files (texts), 1 test file, 1 page

## Constitution Check

- I, II: texts only; nothing new to install. Pass.
- III: nothing is sent; the person is told the truth about stored text. Pass.
- IV: the song is unchanged. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: history stays only added to. Pass.

After the design: no change, no violation.

## Design

- Question (`PromptHistoryPanel`): "The words of this request will be erased from the song's history. The song is not changed. If they are also in the brief, in saved song plans or in composer sessions, they stay there,
  and archives you make later contain them. Continue?" (FR-001)
- Answer (`composer::erasePrompt`): "The prompt text was deleted from this song's history. The song itself, its versions and its other records are unchanged. The same words can still stand in this song: in the brief, in
  saved song plans and in the composer sessions started from them. Saved checkpoint drafts and backups can hold them too, and so can archives, also those you make later." (FR-002)
- The deletion in the store is not touched (FR-003).

## Project Structure

### Documentation (this feature)

```text
specs/4521-mg-4521-delete-words-names-the-copies/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/wording.md
```

### Source Code (repository root)

```text
src/composer/prompt_history.cpp, include/midigenesis/composer/prompt_history.h (comment)
src/gui/prompt_history_panel.cpp
tests/gui/test_prompt_history_panel.cpp
docs/guides/privacy-security.md
```

**Structure Decision**: existing files only.

## Public pages

`docs/guides/privacy-security.md`, "Text that is kept without transcripts", names "Delete words". It changes with this feature (FR-004).

## Complexity Tracking

No violation.
