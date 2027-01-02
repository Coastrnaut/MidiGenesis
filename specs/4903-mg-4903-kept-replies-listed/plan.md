# Implementation Plan: Kept Claude Code answers are listed after a restart

**Branch**: `feat/mg-4903-kept-replies-list` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free reader lists the answer files of the Claude Code route and joins the details of their call records. A small window, opened from Tools, shows the list and the text of the chosen answer.

## Technical Context

**Language/Version**: C++20; Qt 6 only in src/gui

**Primary Dependencies**: `readRecordLines` (MG-4774), `kNoSongProject` and `cliRouteFolder` (MG-4610), `kCliSyntheticModel` and `kCliMaxStreamBytes` (claude_cli.h)

**Storage**: none written. Read: `<data folder>/claude-cli/projects/*/provider/claude-cli/replies/` and `calls.jsonl` beside it

**Testing**: a core check with synthetic folders; an offscreen window test, one part with the stand-in program and a studio that starts again

**Target Platform**: all three

**Performance Goals**: opening the list reads names and records only; the text is read when an entry is chosen

**Constraints**: nothing is written or sent; tests use their own temporary folder

**Scale/Scope**: 3 hours

## Design

| Requirement | Where | Change |
|---|---|---|
| FR-002, FR-003, FR-005, FR-007, FR-008 | new include/midigenesis/ai/cli_kept_replies.h, src/ai/provider/cli_kept_replies.cpp | `readCliKeptReplies(projects)`, `readCliKeptText(reply)` |
| FR-003, FR-004, FR-006, FR-008, FR-009 | new src/gui/cli_kept_replies_dialog.h and .cpp | the window; reads the list when it is opened and shown again |
| FR-001 | src/gui/mainwindow.cpp | Tools > Claude Code replies..., `actionCliKeptReplies` |
| FR-001 | resources/ux/ia-catalogue.json, resources/MANIFEST.json (its hash), src/shell/levels.cpp, src/shell/palette.cpp, tests/cli/studio/parity/parity-map.json, tests/cli/studio/audit/coverage-map.json | the command and the window in the lists that guards compare |
| FR-010 | docs/guides/privacy-security.md | one sentence under "What is kept" |

The window doesn't block the studio, so the person can compare an answer with the song.

## Constitution Check

- Offline default: nothing is sent. Pass.
- Qt-free core: the reader uses no Qt. Pass.
- Privacy: the text is shown only in this window, on the person's own computer; nothing new is stored. Pass.
- No invented information: an entry says only what a file or a record says. Pass.

## Project Structure

specs/4903-mg-4903-kept-replies-listed/: spec, plan, research, data-model, contracts/kept-replies.md, quickstart, tasks, checklists.

Tests: tests/core_standalone/cli_kept_replies_check.cpp (`core.cli_kept_replies`), tests/gui/test_cli_kept_replies.cpp.

## Complexity Tracking

None.
