# Implementation Plan: the composer session and the AI song flow share one limit and one count

**Branch**: `feat/mg-4735-composer-spend-limits` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4735-mg-4735-composer-spend-limits/spec.md`

## Summary

Two changes. `MainWindow::applySpendSafety` reads the parameters-page limits (MG-588) itself, so no caller can leave them out (FR-001, FR-008).
The window owns one `SpendCount` for Claude and one for the local model; the flow's connection and the composer session's provider are both
built on it. The budget layer looks at the count and reserves the request's worst case in one locked step, and books the real use after the
answer (FR-002..FR-005). `SpendCount` is the class of the unmerged MG-4354 branch, taken with the same names and text.

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: the budget layer (MG-176, `src/ai/keys/budget.cpp`), the provider factory (MG-482), the studio's spend safety (MG-833),
the parameter store (MG-588)

**Storage**: none new. The count lives in the window; the song's cost record is unchanged

**Testing**: CTest; a Qt-free check of the count with threads; Qt Test offscreen in the studio window with a stand-in for Claude

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; one short lock per request

**Constraints**: the flow and the composer session send on their own worker threads; the lock is never held while a request is on its way or
while a person is asked

**Scale/Scope**: `budget.h/.cpp`, `provider_factory.h/.cpp`, `mainwindow.h/.cpp`, `ai_connection.cpp`, tests

## Constitution Check

| Principle | Result |
|---|---|
| II. Offline core | Pass: the count is standard C++; the core stays free of Qt |
| III. Safe integrations: limits, no hidden resend, no automatic switch | Pass: limits only become stricter; nothing is repeated or switched |
| V. Honest verification | Pass: planted faults shown red, results only from logs |
| VII. Privacy | Pass: the count holds numbers, model ids and codes only |

Checked again after the design: no change. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4735-mg-4735-composer-spend-limits/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/shared-count.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp   SpendCount; the budget layer checks, reserves and books in it
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   the option spendCount
src/gui/mainwindow.h, .cpp       applySpendSafety reads both pages; spendCount(kind); the composer session's provider
src/gui/ai_connection.cpp        the flow's connection takes the window's count
tests/unit/ or tests/core_standalone/   the count under threads
tests/gui/test_mg4735_one_count.cpp, tests/qt/CMakeLists.txt
```

**Structure Decision**: existing files, two new test files. The test window is `tests/support/studio_accounts.h`.

## Complexity Tracking

None.
