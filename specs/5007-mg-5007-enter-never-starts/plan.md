# Implementation Plan: Enter in a window starts, allows, deletes and stops nothing

**Branch**: `feat/mg-4864-judge-fixes` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5007-mg-5007-enter-never-starts/spec.md`

## Summary

Compose swallows Enter while its plan comes from an AI, the settings window swallows Enter in a field, and no button of the AI page or of
the Extensions window answers to Enter. The test of MG-4864 presses Enter in the real windows and holds the list of all of them.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt Test; the fake Claude Code program and the paid stand-in of `test_safe_questions`

**Storage**: none new; tests write to their own temporary folders

**Testing**: Qt Test, offscreen: `test_safe_questions`, `test_settings_window`

**Target Platform**: Windows x64 first; Linux and macOS build the same tests

**Project Type**: desktop application

**Performance Goals**: each test ends within its 300 s limit

**Constraints**: no real provider, key store or personal folder; `mg_core` untouched

**Scale/Scope**: 4 source files with small changes, 2 test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` changes |
| Offline by default, consent before a send, no silent fallback, no automatic resend | Pass: strengthened, no new send |
| Credentials never shown or logged | Pass: the tests use invented keys in a stand-in for the store |
| Tooling is C++ and CMake | Pass |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5007-mg-5007-enter-never-starts/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── checklists/requirements.md, checklists/enter.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/     panels (Compose, Extensions), settings_window, ai_settings_page
tests/gui/   test_safe_questions.cpp (shared with MG-4864), test_settings_window.cpp
```

**Structure Decision**: each window keeps its own rule. No contract file: nothing outside the program uses this.

## Complexity Tracking

No violations.
