# Implementation Plan: The studio says what became of a stopped paid call

**Branch**: `feat/mg-4864-safe-questions` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4865-mg-4865-stop-send-asks-first/spec.md`

## Summary

The result that goes back to the AI panel and to the brief part carries one sentence about the request. It stands before "nothing will
be resent". The outcome record of a stopped call keeps the call number.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt Test; the fake Claude Code program and the Claude API stand-in of the existing tests

**Storage**: none new; the outcome record beside the call record keeps its form

**Testing**: Qt Test, offscreen: `test_cli_send_preview`, `test_verb_reply_kept`, `test_verb_api_route_follows_limits`

**Target Platform**: Windows x64 first; Linux and macOS build the same code

**Project Type**: desktop application

**Performance Goals**: none beyond the existing test limits

**Constraints**: consent text and outbound text unchanged; `mg_core` untouched

**Scale/Scope**: 5 source files with small changes, 3 test files

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` changes |
| No automatic resend, no silent fallback | Pass: words only; nothing is sent |
| Credentials never shown or logged | Pass: the sentences hold a number, a record name and a file path |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

```text
specs/4865-mg-4865-stop-send-asks-first/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/call-words.md
└── checklists/requirements.md, checklists/stop.md

src/gui/    cli_send_preview (outcome record, words of the window), cli_verb_transport and api_verb_transport (the sentence),
            ai_verb_transport.h (its field), ai_verb_panel and brief_editor (where it is shown)
tests/gui/  test_cli_send_preview.cpp, test_verb_reply_kept.cpp, test_verb_api_route_follows_limits.cpp
```

**Structure Decision**: the two transports write the sentence, since only they know whether a request went out.

## Complexity Tracking

No violations.
