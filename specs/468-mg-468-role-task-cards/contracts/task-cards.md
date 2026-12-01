# Contract: role task cards (MG-468)

Header `include/midigenesis/orchestration/role_task_cards.h` (mg_core).

| Function | Contract |
|---|---|
| `buildTaskCard(task, attempts, candidates)` | pure; fields per data-model.md; no I/O |
| `roleTaskCardsFor(service, session)` | read-only; errors `orch.session.not_found`, `orch.session.corrupt`, `cand.*`, `ws.store.*`; cards in queue order |
| `TaskCard::lines()` | 7 lines: title, Assignment, Scope, Provider, Status, Budget, Last result |
| `TaskCard::modelText()` | "mock provider (protocol test, not a real model)" > "model <label>" > "no model (offline native algorithms)" > "model not recorded" |
| `TaskBudgetView::text()` | "calls <attempts> of <budget> allowed[; reserved <amount>][; reported usage <in> in / <out> out tokens (<n> attempts)][; reported cost <amount>][; usage unknown for <n> attempts]" |

State cues (`vizCue`): queued ◌, ready ▷, running ▶, waiting_approval ◐, succeeded ✔, failed ✗, cancelled ∅,
interrupted ‖, uncertain ⁇ (word always beside the symbol). The MG-467 "assigned" symbol becomes ◆ so no two cues
share a symbol.

Panel `mg::gui::RoleTaskCardsPanel`: `refresh()`, `sessionCount()`, `selectSession(i)`, `setRoleFilter(role)`,
`roleFilter()`, `cardCount()`, `cardText(i)`, `cardColor(i)`, `selectCard(i)`, `statusText()`, `listingText()`,
`cards()`, signal `cardActivated(taskId)`.
