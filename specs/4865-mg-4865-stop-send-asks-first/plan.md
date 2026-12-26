# Implementation Plan: Closing the window during a Claude Code send asks first

**Branch**: `feat/mg-4864-safe-questions` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4865-mg-4865-stop-send-asks-first/spec.md`

## Summary

The Claude Code window asks before it stops a running send, waits for the end of the send and then closes. The result that goes back to
the AI panel and the brief part carries one sentence about the call, which stands before "nothing will be resent".

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt Test; the fake Claude Code program of the existing tests

**Storage**: none new; the outcome record beside the call record keeps its form

**Testing**: Qt Test, offscreen: `test_cli_send_preview`, `test_verb_reply_kept`, `test_safe_questions`

**Target Platform**: Windows x64 first; Linux and macOS build the same code

**Project Type**: desktop application

**Performance Goals**: none beyond the existing test limits

**Constraints**: no second send; consent text and outbound text unchanged; `mg_core` untouched

**Scale/Scope**: 5 windows and transports with small changes, 3 test files

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` changes |
| No automatic resend, no silent fallback | Pass: a stopped send is never repeated |
| Credentials never shown or logged | Pass: the new sentences hold a number and a file path only |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

```text
specs/4865-mg-4865-stop-send-asks-first/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/closing-question.md
└── checklists/requirements.md, checklists/stop.md

src/gui/    cli_send_preview (question, stop, end), cli_verb_transport and api_verb_transport (the sentence),
            ai_verb_transport.h (its field), ai_verb_panel and brief_editor (where it is shown)
tests/gui/  test_cli_send_preview.cpp, test_verb_reply_kept.cpp, test_safe_questions.cpp (one row)
```

**Structure Decision**: the change stays in the window and the two transports; the core's run state is untouched.

## Complexity Tracking

No violations.
