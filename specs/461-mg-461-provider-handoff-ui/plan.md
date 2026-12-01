# Implementation Plan: MG-461 Provider handoff UI

**Branch**: `worktree-agent-a7f7444ad5f4fe8bf` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/orchestration/provider_handoff.h`, `src/orchestration/provider_handoff.cpp`, mg_core):

`previewHandoff(song, sessions, scope, target, budgetLabel)` is read-only. It validates the target profile id. It reads
the MG-494 `resumeOverview` to find tasks with an unresolved request or tool-loop turn. It classifies every task in
scope (role and keys) in this order:
- done tasks are kept and never re-sent;
- tasks in progress (running, waiting for approval, uncertain) are kept;
- tasks with an unresolved request or tool-loop turn are kept;
- tasks already on the target profile are kept;
- for a provider target, tasks of offline-only roles (MG-208 `RoleProfile::mayUseProvider`) are kept;
- every other task is switched.

For each switched task it builds the MG-361 `buildTaskContextFor` summary (bytes, estimated tokens, hash, base
revision, tools). For the first switched task it keeps the full context as formatted JSON. For a provider target it
rechecks the MG-485 session budget. The budget must exist. When there is a request limit, the remaining requests must
cover the switched tasks. A known-cost limit that is already reached refuses. Unknown-cost attempts are named in the
text.

`applyHandoff(..., consentConfirmed, actor)` is person-only and refuses read-only projects. It reruns the preview, so
consent and budget are checked again at that moment, and refuses with `orch.handoff.consent`, `orch.handoff.budget` or
`orch.handoff.nothing`. It then calls MG-494 `ResumeRouter::switchProvider` for each switched task.

GUI (`src/gui/provider_handoff_dialog.{h,cpp}`): `ProviderHandoffDialog` (QDialog) has a role combo, a target combo
(offline first, then the host's targets), a task table (task, state, current provider, "moves: ..." or "stays: ...")
and a read-only context preview. A consent note and a budget line explain what applies. "Hand off" calls the host
`ConsentCheck` for provider targets. Declining shows "nothing was changed"; a missing gate counts as declined. Then it
calls `applyHandoff`. Read-only projects disable Hand off and show the reason. Nothing is sent from the dialog.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the dialog
**Dependencies**: MG-360 assignment, MG-361 role context, MG-494 resume overview and router, MG-485 budget ledger,
MG-208 role profiles, MG-341 journal
**Testing**: `core.provider_handoff` (Qt-free, memory store): classification, context preview schema and no song title,
consent and budget refusals, unknown requests, offline-only roles, invalid target, done tasks untouched, request census
unchanged. `test_provider_handoff_dialog` (offscreen, SQLite, consent declined/accepted, reopen, offline without
consent, read-only, names).

## Constitution Check

| Principle | Status |
|---|---|
| III Consent/budget/no silent fallback | Pass: consent required at apply for provider targets; budget rechecked; nothing switches by itself |
| VII Privacy | Pass: preview built from minimized role context (no title, no conversation) |
| V Test-first | Pass |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/provider_handoff.h, src/orchestration/provider_handoff.cpp
src/gui/provider_handoff_dialog.h, src/gui/provider_handoff_dialog.cpp
tests/core_standalone/provider_handoff_check.cpp, tests/gui/test_provider_handoff_dialog.cpp
docs/round3/research/mg-461-provider-handoff-ui.md
```

## Complexity Tracking

Each switch is its own existing MG-360 transaction. All checks run before the first switch. A failure mid-way names
the task, and earlier switches remain valid recorded decisions.
