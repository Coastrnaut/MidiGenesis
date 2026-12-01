# Implementation Plan: MG-468 Role task cards

**Branch**: `worktree-agent-a0a1c2bec0e2554d8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

One card per durable task, generated from stored records only. A pure builder takes one task view and its stored
attempts (with journal-linked provider-ledger rows) and stored candidates; a loader reads them one snapshot at a time
(the SQLite adapter allows one open transaction per connection, so the session/attempt reader is released before the
MG-363 candidate reads). A Qt panel lists the cards with a session chooser and a role filter.

Core (Qt-free, module `orchestration`):
- `include/midigenesis/orchestration/role_task_cards.h`, `src/orchestration/role_task_cards.cpp`:
  `TaskAttemptView`, `TaskBudgetView`, `TaskLastResult`, `TaskCard` (also `regionScope`, `results` - every stored
  candidate, used by MG-470), `buildTaskCard(task, attempts, candidates)`, `TaskCardSet{session, cards, forRole, text}`,
  `roleTaskCardsFor(service, session)` (reader: `loadSessionFrom`, `attemptsForSession`, `journalEntry`,
  `providerAttempt`, `providerBudget`; then `listCandidates` per task).
- `agent_viz.cpp`: cues for the nine MG-357 state names (distinct symbols; tokens statusOffline, statusSaving,
  statusProposal, statusAccepted, statusFailed, statusLocked, statusNotSaved, statusUncertain).

Qt (mg_gui): `src/gui/role_task_cards_panel.{h,cpp}`: session combo (durable sessions newest first, from
`roleCatalogSources`), role filter combo (All roles + 20 roles), card list (QListWidget, one multi-line item per card,
word wrap, symbol + word + token colour, accessible text = card text), Refresh, status line; `cardActivated(taskId)`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets in the GUI only.
**Primary Dependencies**: MG-357/359/360 (tasks, history, assignment), MG-339..341 (attempts, journal), MG-485
(provider ledger), MG-363 (candidate store), MG-467 (cues, sources).
**Storage**: none new; read snapshots only.
**Testing**: `core.agentviz_task_cards` (memory store fixture with ledger, journal and candidates; oracle from rows);
`test_role_task_cards_panel` (on-disk SQLite workspace; session switch, role filter, keyboard, naming, no writes).
**Constraints**: zero writes, zero network; unknown usage never estimated; mock never labelled as a model.
**Scale/Scope**: up to 512 tasks per session; one listCandidates call per task.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first; mocks never real | Pass (mock candidates labelled; model only from ledger or non-mock candidates) |
| VI Honest claims | Pass (unknown usage stays unknown; no remaining-budget estimate) |
| VII Privacy | Pass (no prompt text, transcripts or credentials; opaque profile ids) |
| Studio 2.0 durable workspace | Pass (read-only, one snapshot at a time) |

## Project Structure

```text
include/midigenesis/orchestration/role_task_cards.h, src/orchestration/role_task_cards.cpp, src/orchestration/agent_viz.cpp
src/gui/role_task_cards_panel.{h,cpp}
tests/core_standalone/agentviz_task_cards_check.cpp, tests/gui/test_role_task_cards_panel.cpp, tests/agentviz.cmake
docs/round3/research/mg-468-role-task-cards.md; sources S841, S842
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
