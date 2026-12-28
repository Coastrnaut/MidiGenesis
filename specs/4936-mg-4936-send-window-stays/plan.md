# Implementation Plan: The Claude Code send window stays until the send has ended

**Branch**: `feat/mg-4864-safe-questions` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4936-mg-4936-send-window-stays/spec.md`

## Summary

Escape and the close button show how to stop a running send. The send's thread owns copies of what it uses and is joined by the window
alone. The outcome is shared, so that the caller can read it when the window is gone. A Stop is remembered from the press of Send until
the send ends. The studio's closing question covers this window.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt Test; the fake Claude Code program of the existing tests

**Storage**: none new

**Testing**: Qt Test, offscreen: `test_cli_send_preview`, `test_safe_questions`

**Target Platform**: Windows x64 first; Linux and macOS build the same code

**Project Type**: desktop application

**Performance Goals**: none beyond the existing test limits

**Constraints**: no second send; consent text and outbound text unchanged; `mg_core` untouched

**Scale/Scope**: 4 source files with their headers, 2 test files

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` and `src/qt` change |
| No automatic resend, no silent fallback | Pass: a stopped send is never repeated |
| Consent before the first call | Pass: unchanged |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

```text
specs/4936-mg-4936-send-window-stays/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/send-window.md
└── checklists/requirements.md, checklists/send.md

src/gui/    cli_send_preview (Escape, Stop, thread, shared outcome), cli_verb_transport (window on the heap, result),
            mainwindow (closing the studio)
src/qt/     cli_studio_route (a Stop before the start)
tests/gui/  test_cli_send_preview.cpp, test_safe_questions.cpp
```

**Structure Decision**: the rule for a Stop sits in the route, which alone knows whether Claude Code has started.

## Complexity Tracking

No violations.
