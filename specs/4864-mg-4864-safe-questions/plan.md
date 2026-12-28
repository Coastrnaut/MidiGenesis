# Implementation Plan: Enter and Escape never spend, delete, stop paid work or give consent

**Branch**: `feat/mg-4864-safe-questions` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4864-mg-4864-safe-questions/spec.md`

## Summary

Each question that can spend, allow, delete or stop names its harmless answer as the preset and as the answer for Escape. The Claude
keys window asks before it removes a key. Decision keys do not repeat. One test opens the real questions, presses the four answers
and counts requests at a stand-in; it also holds the list of every question box and compares it with the source.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt Test; the fake Claude Code program and the loopback server of the existing tests

**Storage**: none new; tests write to their own temporary folders

**Testing**: Qt Test, offscreen, registered by the existing pattern for `tests/gui/test_*.cpp`

**Target Platform**: Windows x64 first; Linux and macOS build the same test

**Project Type**: desktop application

**Performance Goals**: the test ends within its 300 s limit

**Constraints**: no real provider, key store or personal folder; consent wording unchanged; `mg_core` untouched

**Scale/Scope**: 12 source files with small changes, 2 test files changed, 1 new

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only `src/gui` changes |
| Offline by default, consent before a send, no silent fallback, no automatic resend | Pass: strengthened, no new send |
| Credentials never shown or logged | Pass: the new question names the key's label only |
| Tooling is C++ and CMake | Pass |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4864-mg-4864-safe-questions/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/question-list.md
├── checklists/requirements.md, checklists/safety.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/          composer_session, brief_editor, storage_dialog, prompt_history_panel, factory_run_page, template_panel,
                  panels, mainwindow, approval_inbox_panel, candidate_decisions_panel, keys_panel
tests/gui/        test_safe_questions.cpp (new), test_private_routes.cpp (what is counted)
tests/cli/studio/keys/test_keys_panel.cpp (the new question is answered)
tests/qt/CMakeLists.txt (the new test gets the fake program and the source folder)
```

**Structure Decision**: repairs stay where each question is built. No shared helper for questions: the list in the test is what keeps
them right, and a helper would touch every neighbour branch.

## Complexity Tracking

No violations.
