# Implementation Plan: The Transcripts window names the AI text that is kept unencrypted

**Branch**: `feat/mg-4496-4498-audit` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4522-mg-4522-transcripts-window-tells-the-truth/spec.md`

## Summary

The explaining text of the window loses its false sentence and gains one paragraph about the readable texts. Nothing else changes.

## Technical Context

**Language/Version**: C++20, Qt 6 (window part)

**Primary Dependencies**: none new

**Storage**: unchanged

**Testing**: CTest; the window's own test, offscreen

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop studio

**Performance Goals**: none

**Constraints**: storing and deleting stay as they are

**Scale/Scope**: 1 source file (text), 1 test file

## Constitution Check

- I, II: a text only; nothing new to install. Pass.
- III: nothing is sent; the person is told the truth about stored text. Pass.
- IV: songs are unchanged. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: no record is changed. Pass.

After the design: no change, no violation.

## Design

The new paragraph (FR-002, FR-003): "Some AI text is kept as readable text, also when transcripts are off: every answer of Claude Code, in your application data folder; the chart an AI wrote, in the song that uses it; the text of
refused song plans and the notes of refused answers, in the song. The buttons of this window do not reach these."

The sentence "nothing is ever saved unencrypted" is removed (FR-001). All other sentences stay (FR-004).

## Project Structure

### Documentation (this feature)

```text
specs/4522-mg-4522-transcripts-window-tells-the-truth/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/wording.md
```

### Source Code (repository root)

```text
src/gui/transcript_controls.cpp
the window's test (defaultsApplyAndAccessibility)
```

**Structure Decision**: existing files only.

## Public pages

`docs/guides/privacy-security.md`, "Text that is kept without transcripts", names this behaviour. It is already right and doesn't change; the window now agrees with it.

## Complexity Tracking

No violation.
