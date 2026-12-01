# Implementation Plan: MG-463 Cost and token view

**Branch**: `worktree-agent-a417727c7a80cfd3a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A read model over the MG-485 durable ledger plus a read-only composer panel; no new table, no migration.

1. **Read model** (`include/midigenesis/workspace/cost_token_view.h`, mg_core ws). `costTokenView(store, label)` reads
   the session budget, its role budgets and its attempts in one read snapshot and derives: one row per attempt (counted
   charge from the ledger's own `attemptCharge`, token source reported / reserved estimate / none, cost source estimate / reserved estimate /
   unknown / none, open flag), totals (`sumUsage`), cap rows per dimension for the session and each role budget (limit or
   none, settled, held by open attempts, remaining = max(0, limit - all charges), remaining cost marked an upper bound
   when any counted cost is unknown), and per-provider-profile shares. `budgetPeriods(store, configured)` lists labels
   from audit rows, `budget.renewed` events (from/to) and caller-supplied labels, sorted, de-duplicated, each with
   whether a session budget exists. `formatCostMicros(optional micros, currency)` prints exact decimals or "unknown".
2. **Panel** (`src/gui/cost_token_panel.{h,cpp}`, mg_gui). `CostTokenPanel` (store source + configured-label source):
   period combo box, cap table, attempt table, totals label, Refresh; all text; accessible names; read-only. Added to
   the AI composer tabs (`composerTabs`) as "Cost and tokens" next to MG-462's tab.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (CI VS 2022: compile-time constants via static_assert)
**Primary Dependencies**: mg_core ws (store port, MG-485 `attemptCharge`, `sumUsage`, records); mg_gui (Qt Widgets)
**Storage**: existing `provider_budgets`, `provider_attempts`, `provider_audit`, `events`; read-only
**Testing**: `core.cost_token_view` (Qt-free, memory store: attempt matrix with an independent oracle over stored rows,
unknown never zero, caps and bounds, provider shares, switch adds up, renewal periods, read-only, formatting table);
`test_cost_token_panel` (offscreen Qt over a real SQLite file: tables and labels, close/reopen identical, provider B
attempt added after reopen accumulates, accessible names, no write on refresh)
**Constraints**: read-only; computed only from durable rows; core Qt/network-free; text holds labels, ids, codes, numbers
**Scale**: attempts per period bounded by the ledger (each a reserved request); view is O(attempts)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: read model in mg_core ws; Qt only in the panel |
| III Safe integrations (budgets, no unauthorized spending) | Pass: displays the persistent limits; changes nothing |
| V Test-first | Pass: red log recorded before implementation |
| VI Honest numbers | Pass: only stored values; estimates and unknowns labelled; no claimed provider bill |
| Studio 2.0 durability | Pass: budget persisted across restart; view derived from the durable ledger |

Post-design re-check: pass.

## Thread and transaction boundaries

One store read snapshot per view (budget, role budgets, attempts) so the numbers are mutually consistent; label listing
uses one snapshot. The panel reads on the UI thread when shown or refreshed (bounded rows) and never writes.

## Project Structure

```text
include/midigenesis/workspace/cost_token_view.h, src/workspace/cost_token_view.cpp
src/gui/cost_token_panel.h, src/gui/cost_token_panel.cpp, src/gui/studio_shell.cpp (one tab)
tests/core_standalone/cost_token_view_check.cpp, tests/gui/test_cost_token_panel.cpp, tests/composer_controls.cmake
docs/round3/research/cost-and-token-view.md, docs/research/sources.json, docs/research/source-register.md (S831)
```

## Complexity Tracking

None.
