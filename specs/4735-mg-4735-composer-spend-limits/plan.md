# Implementation Plan: every paid page of a window shares one limit and one count

**Branch**: `feat/mg-4735-composer-spend-limits` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4735-mg-4735-composer-spend-limits/spec.md`

## Summary

The window owns one `SpendCount` for Claude and one for the local model. `MainWindow::enterInSongRecord`, which every paid page passes before
it sends, hands the window's count to the provider chain (FR-002, FR-008). `MainWindow::applySpendSafety` reads the limits of both pages itself
(FR-001); the two pages that do not use it, Test connection and the status check, read them through the same helper, `qt::parameterLimits`.
The budget layer looks at the count and holds the request's estimate in one locked step, and books the real use after the answer
(FR-003..FR-005). Batches are not sent through that layer: the Provider studio holds a batch in the same count before it sends it.
`ai::limitReachedText` makes the one sentence of a refusal (FR-006), and the composer session's text names the roles that went on offline (FR-011).
The session's record keeps those roles and marks the changes they made, so that a restart does not lose it.
`SpendCount` is the class of the unmerged MG-4354 branch, taken with the same names.

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: the budget layer (MG-176, `src/ai/keys/budget.cpp`), the provider factory (MG-482), the studio's spend safety (MG-833),
the parameter store (MG-588)

**Storage**: two optional fields in the stored composer session (data-model.md); a session without them reads as before. The count lives in the window; the song's cost record is unchanged

**Testing**: CTest; a Qt-free check of the count with threads; Qt Test offscreen in the studio window with a stand-in for Claude

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none; one short lock per request

**Constraints**: the pages send on their own worker threads; a provider object sends one request at a time; the lock is never held while a request is on its way or
while a person is asked

**Scale/Scope**: the budget layer, the provider factory, the role runner's failure text, the window and the pages that send; tests and the guide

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
include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp          SpendCount, limitReachedText; the budget layer checks, holds and books
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   the option spendCount (the option budgetSession goes)
include/midigenesis/qt/provider_parameters.h, src/qt/provider_parameters.cpp   parameterLimits
src/qt/studioprefs.cpp           studioChainLimits also says which page set the limit that holds
src/orchestration/roles/role.cpp, src/orchestration/coordinator.cpp   the limit's text in the role's reason and outcome, and with each change that its offline engine made
src/gui/mainwindow.h, .cpp       spendCount(kind), enterInSongRecord, applySpendSafety, Generate > Compose
src/gui/ai_connection.cpp, src/gui/ai_song_flow.cpp   the flow, the AI actions and the AI verbs
src/gui/composer_session.h, .cpp   the sentence about roles that went on offline, also after a restart and Cancel; the mark in a change's row
include/midigenesis/workspace/session_record.h, src/workspace/session_record.cpp   the offline roles and the mark
src/qt/consent.cpp               the same sentence for the Models panel's request limit
src/gui/provider_parameters_panel.cpp   what the limits count, beside them
src/gui/panels.h, .cpp           Test connection
src/gui/provider_studio.h, .cpp  status check and batches; what all pages used; what the limits count
include/midigenesis/ai/batch_route.h, src/ai/provider/batch_route.cpp, batch_send.cpp   the refusal of a batch offer, with an open batch named
tests/core_standalone/shared_spend_count_check.cpp, tests/privacy_provider.cmake
tests/gui/test_mg4735_one_count.cpp, tests/qt/CMakeLists.txt
docs/guides/ai-composer.md
```

**Structure Decision**: existing files, two new test files. The test window is `tests/support/studio_accounts.h`.

**Not split**: the count is set in one place for all pages, so a first part with two pages would need code to keep the others out. If the
pages had to be joined separately, that code would be thrown away by the second part.

## Complexity Tracking

None.
