# Implementation Plan: An unstored first answer says that a request was sent

**Branch**: `feat/mg-4998-4999-claude-wait` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The AI context action window (`src/gui/context_action_dialog.cpp`) shows "Not created: <reason>" whenever the core
action fails with nothing stored (line 482), also when requests were already sent. The window already counts the
requests it sent (`asked_`, raised in `onRequest`). It will also count the answers that came back (by wrapping the call's
`onAnswer` hand-over), and when the action fails with nothing stored after one or more requests it shows the sentence of
FR-001/FR-002 instead. With no request sent, the text stays "Not created: <reason>". GUI only.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI only)
**Primary Dependencies**: mg_orchestration's ContextActionService (unchanged)
**Storage**: the song's SQLite store (unchanged); tests make its write fail with a trigger
**Testing**: Qt Test, offscreen (`tests/gui/test_mg4400_earlier_answers_listed.cpp`), stand-in model
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: desktop application
**Constraints**: no request is sent again by itself; core unchanged (MG-4400 core test firstStoreFails stays)
**Scale/Scope**: one window, about 20 lines of code, two test slots

## Constitution Check

- Qt-free core: untouched (GUI only). PASS
- Offline default / no silent resend: the change only shows text; no request is added or repeated. PASS
- Mocks never count as real models: the stand-in model is used in tests only. PASS
- Visible wording is a default, listed for the owner. PASS

## Project Structure

```text
src/gui/context_action_dialog.h / .cpp     # answers-arrived count; the sentence when nothing was stored after a request
tests/gui/test_mg4400_earlier_answers_listed.cpp   # two new slots
tests/qt/CMakeLists.txt                    # registration (foreach of the mg4400 tests)
```

**Structure Decision**: extend the existing window and its MG-4400 test file; no new files of product code.

## Complexity Tracking

None.
