# Implementation Plan: MG-462 Offline fallback choice

**Branch**: `worktree-agent-a417727c7a80cfd3a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Two parts, both over existing durable authorities (no new tables, no migration):

1. **Offer model and choice** (`include/midigenesis/orchestration/offline_fallback.h`, mg_core orch).
   `offlineFallbackOffers(store)` derives, read-only, one offer per unfinished task (queued, ready, failed, interrupted,
   uncertain; session not completed or cancelled) whose mirrored provider profile is not `offline` and that has a failure signal
   (task failed / interrupted / uncertain, or a pending MG-493 pause whose ledger attempt has the same role and provider
   profile), plus one offer per pending pause matched to no such task. Every offer's `target` is the constant
   `kOfflineProfile`; there is no field for a remote target. Blocked offers: an MG-341 pending decision with outcome
   unknown / response incomplete, or an MG-494 loop in `decision_needed`, on the task, or task status uncertain.
   `OfflineFallback::chooseOffline(key, actor)` is person-only (`orch.fallback.not_permitted`), re-derives the offers
   from the store and looks the key up (`orch.fallback.missing` when no current offer has it - the caller cannot inject
   a target), refuses blocked offers (`orch.fallback.blocked`), reassigns the task through
   `ResumeRouter::switchProvider(task, "offline", false, user)` (MG-360 history, reason "resume: continue offline"),
   then resolves each listed pause with `ProviderPauseLog::resolve(ContinueOffline)` (a pause already resolved
   elsewhere is skipped). It never reads, writes or supersedes candidates, proposals or decisions.
2. **Composer panel** (`src/gui/offline_fallback_panel.{h,cpp}`, mg_gui). `OfflineFallbackPanel` takes a store source
   function (the attached song workspace's store, or null) and shows the offers as text rows, a details label, buttons
   "Continue offline" (acts on the selected row only), "Not now" (clears the selection, writes nothing) and "Refresh",
   and a text status line. Accessible names on every control, keyboard order list -> buttons, no colour-only state
   (blocked rows say "Blocked:" in text). The Studio 2.0 shell adds it as an "Offline fallback" tab of the AI composer
   tab widget (`composerTabs`) with the store of the document's workspace service.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (CI VS 2022: compile-time constants via static_assert)
**Primary Dependencies**: mg_core orch (MG-360 AssignmentService, MG-494 ResumeRouter), ws (MG-341 RequestJournal,
MG-493 ProviderPauseLog, MG-494 openLoops, store port); mg_gui (Qt Widgets) for the panel
**Storage**: existing `tasks`, `events`, `provider_attempts`, `request_journal`; no migration
**Testing**: `core.offline_fallback` (Qt-free, memory store: offer matrix, read-only listing, actor refusals, blocked
offers, choice effects, candidate fingerprint, no provider calls); `test_offline_fallback_panel` (offscreen Qt over a
real SQLite workspace: rows, choice by keyboard, status text, accessible names, close/reopen persistence)
**Constraints**: nothing sends; offers derived, never stored; core Qt/network-free
**Scale**: offers bounded by unfinished tasks (<= session task bound) and pending pauses (10,000 scan limit, as MG-494)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: offer model in mg_core orch; Qt only in the panel |
| III Safe integrations, no hidden fallback | Pass: offline is the only target, chosen by a person; no send, no retry |
| V Test-first | Pass: red log recorded before implementation |
| VI Honest | Pass: mocks only; no real provider; nothing claimed about offline musical quality |
| Studio 2.0 human control / durability | Pass: person-only decision through the durable assignment and pause authorities |

Post-design re-check: pass.

## Thread and transaction boundaries

- Listing: one read snapshot per authority (store read, journal pending decisions, pauses, loops); no writes.
- Choice: the reassignment is one store write transaction (MG-360); each pause resolution is one transaction (MG-493).
  A failure between them leaves the task offline and the pause pending; the pause then appears as its own offer
  (matched to no task) and can be resolved by the same choice. Documented in the contract.
- The panel runs listing and choice on the UI thread (small single transactions, like the MG-492 transcript
  controls); it never starts generation.

## Project Structure

```text
include/midigenesis/orchestration/offline_fallback.h, src/orchestration/offline_fallback.cpp
src/gui/offline_fallback_panel.h, src/gui/offline_fallback_panel.cpp, src/gui/studio_shell.cpp (one tab)
tests/core_standalone/offline_fallback_check.cpp, tests/gui/test_offline_fallback_panel.cpp, tests/composer_controls.cmake,
tests/CMakeLists.txt (include)
docs/round3/research/offline-fallback-choice.md, docs/research/sources.json, docs/research/source-register.md (S830)
```

## Complexity Tracking

None.
