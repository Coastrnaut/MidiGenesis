# Implementation Plan: Paid sends pause while saving fails

**Branch**: `spec/high-4670-4688` (MG-4707) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4707-mg-4707-pause-paid-sends-on-save-failure/spec.md`.

## Summary

One studio check, "may paid work start", answered by the open `StudioDocument` (`criticalPersistenceAvailable()`), is
handed to every layer a studio paid send passes: the window's provider chain (`composeWithProvider`), the API and
Claude Code verb transports, the AI connection, and the Claude Code route. Each refuses with `persistence.paused` before
consent, budget and journal. The studio's request journals get the document's save tracker. The Claude Code route also
latches a failed call-record write. The factory stops when its `start` event cannot be appended. The workbench disables
Approve and Audition candidate for an unsaved preview.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: Qt studio (`src/gui`, `src/qt`); Qt-free `src/workspace` (journal) and `src/ai/factory`.

**Storage**: none new.

**Testing**: CTest. Window compose: `tests/gui/test_mg4051_compose_fallback_announced.cpp` style (fake provider counting
requests). Verb transports: `tests/gui/test_verb_reply_kept.cpp` (real transports over fakes). Claude Code route:
`tests/qt/test_claude_cli_studio_route.cpp` (fake Claude Code). Journal: a studio journal case in the workspace request
journal tests. Factory: `tests/core_standalone/factory_run_check.cpp` (write seam). Workbench:
`tests/gui/test_workbench_workspace.cpp`. All Qt tests offscreen.

**Planted save failure**: the document's save tracker is put in the failed state by the existing failing-store seam used
by the MG-833 test (`composer_session` "Not started: saving the song is failing"); named in tasks.

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: one boolean read per send.

**Constraints**: mg_core stays Qt-free (the check reaches core layers as a plain `std::function<bool()>` or a
`const SaveTracker*`); no automatic resend; new texts owner wording.

**Scale/Scope**: about 9 source files, 6 test files.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| II Local-first, offline | no new network; paused sends make none | pass |
| III Safe optional integrations | no silent fallback: a pause is announced and nothing switches provider | pass |
| V Proportionate verification | one plant per FR with a named red test | pass |
| VI Honest quality | the reason is shown; nothing is queued silently | pass |
| Studio 2.0 (save before requests; pause billable work on save failure; no auto-resend) | applied on every paid door | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001**: `composeWithProvider` (`src/gui/mainwindow.cpp:2208`) checks `doc_->criticalPersistenceAvailable()` right
  after the provider gate (`:2212-2215`) and before the private-marks and consent steps; status text owner wording.
- **FR-002**: `installApiVerbTransport` / `installCliVerbTransport` take (or read from a shared studio holder) a
  `std::function<bool()> mayStartPaidWork`; each transport's `send` returns a refusal `persistence.paused` when it is
  false. `ai_connection.cpp:525, 646` ask the same function before sending. The function is set by the window when a
  document is opened or attached (`StudioDocument`), returning true when no document folder is attached.
- **FR-003**: `ComposerServices` (`src/gui/composer_tabs.h:27-37`) and the recovery journal (`document.cpp:1644`) call
  `journal.setSaveTracker(&ws_->tracker)` (a new `StudioDocument::saveTracker()` accessor).
- **FR-004**: `CliStudioRoute` gains `setMayStartPaidWork(...)` and a `recordFailed_` latch set when `appendLine`
  (`cli_studio_route.cpp:842`) returns false and cleared on the next successful call-record write; `send` refuses
  before starting Claude Code while either says no.
- **FR-005**: `factory_run.cpp:1330`: when `appendEvent(... "start" ...)` returns false, set `halt = "stopped"`,
  `haltCode = "factory.event_unsaved"` and return before `sender->send` (`:1369`), as the record-write failure does at
  `:1325-1328`.
- **FR-006**: `ComposerWorkbench::refreshButtons` (`composer_workbench.cpp:681-693`): when `doc_->attached()`, the
  candidate counts only if `wsPreview_ && wsPreview_->saved`.
- **FR-008** (lead decision 2026-12-25): `ProviderStudio::runProvider` (`src/gui/provider_studio.cpp:1250-1359`) and
  `sendBatch` (`:690-717`) ask the studio holder after the mode is known to be real and before payload approval and
  consent; the refusal is returned as the outcome/text the Provider studio already shows; `runMock` unchanged.
- **FR-009** (lead decision 2026-12-25): `StudioDocument::mayStartPaidWork()` is false when attached and either
  `!criticalPersistenceAvailable()` or `workspaceService()->readOnly()`. The composer session's start
  (`composer_session.cpp:595`) uses `mayStartPaidWork()` instead of `criticalPersistenceAvailable()` (reason text per
  cause, owner wording). `keepAnswerNow` (`:1255`) returns a reason for an attached read-only workspace ("the song folder
  is read-only; the answer could not be stored, so nothing more is sent") instead of `std::nullopt`; with no bridge
  (legacy, no folder) it keeps returning `std::nullopt`.
- **FR-007**: no retry hook is added; the test asserts zero sends after recovery without a new action.

## Planted faults

| FR | Plant | Red test |
|---|---|---|
| FR-001 | remove the window check | window compose case (one request seen) |
| FR-002 | transport ignores the check | verb transport case in `test_verb_reply_kept` |
| FR-003 | tracker not set | studio journal case (intent recorded) |
| FR-004 | ignore `appendLine` result | route case in `test_claude_cli_studio_route` |
| FR-005 | ignore the start-event result | `factory_run_check` event-unsaved case |
| FR-006 | enable from the preview alone | `test_workbench_workspace` unsaved-preview case |
| FR-007 | resend on recovery | recovery case counts one extra request |
| FR-009 | read-only treated as "nothing durable, go on" / start checks only the tracker | `test_composer_session` read-only case (one request seen) |
| FR-008 | remove the Provider studio check | `test_provider_studio` save-failing case (one request seen) |

## Project Structure

```text
src/gui/mainwindow.cpp, document.cpp/.h, composer_tabs.h, ai_connection.cpp, api_verb_transport.*, cli_verb_transport.*,
composer_workbench.cpp, provider_studio.cpp
src/qt/cli_studio_route.cpp/.h
src/ai/factory/factory_run.cpp
tests/gui/test_mg4051_compose_fallback_announced.cpp, test_verb_reply_kept.cpp, test_workbench_workspace.cpp,
test_provider_studio.cpp
tests/qt/test_claude_cli_studio_route.cpp
tests/core_standalone/factory_run_check.cpp (+ a studio-journal case under tests/workspace)
```

**Structure Decision**: one check passed down, not re-derived per door.

## Complexity Tracking

None.
