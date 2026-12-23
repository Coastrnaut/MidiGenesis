# Implementation Plan: Generate > Compose keeps the person's limits and is entered in the song's cost record

**Branch**: `fix/mg-4280-4281-cost` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4280-mg-4280-compose-keeps-limits-and-booking/spec.md`

## Summary

Both Compose jobs take only the prices from the Provider studio. They now take the same spend safety as the composer
session and the Create page (`MainWindow::applySpendSafety`, MG-833): the limits, the prices and the entry in the song's
record. Because every Compose builds its own provider chain, the window keeps what its earlier Compose requests used and
hands it to the next chain, so the limits hold for the session.

## Technical Context

**Language/Version**: C++20, MSVC of record; Clang and GCC on the development platforms

**Primary Dependencies**: Qt 6 (Widgets, Core), the shared provider factory (MG-482), the budget layer (MG-176), the song's
provider ledger (MG-485, MG-833)

**Storage**: the song workspace database (existing provider budget tables; no migration)

**Testing**: CTest, Qt Test offscreen, MOCK adapter behind the real chain (`ProviderFactory::setAdapterBuilder`)

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop app with a Qt-free core

**Performance Goals**: none new; one short database write before and after a request that takes seconds

**Constraints**: `mg_core` stays free of Qt; no request may be sent by the tests; nothing unlimited may change

**Scale/Scope**: 2 jobs in `src/gui/mainwindow.cpp`, 1 option in the factory, 1 small type in the budget header

## Constitution Check

| Principle | Result |
|---|---|
| II. Offline core | Pass: the new type in `include/midigenesis/ai/budget.h` is plain C++; the offline planner is unchanged |
| III. Safe integrations: cost budgets, no hidden fallback, no resend | Pass: this change closes a gap in "rate/cost budgets are mandatory"; a stopped plan is announced; retries stay off |
| V. Honest verification | Pass: red test first, two planted faults, results only from logs |
| VII. Privacy | Pass: the entry holds labels, numbers and codes; the tests use invented keys and print none |
| Studio 2.0: pause billable work on storage failure | Pass: a request that cannot be entered is not sent |

Checked again after the design: no change. No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4280-mg-4280-compose-keeps-limits-and-booking/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/compose-spend.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget.h             BudgetSession; BudgetedProvider::continueFrom
include/midigenesis/qt/provider_factory.h   ProviderChainOptions::budgetSession
src/qt/provider_factory.cpp                 the budget layer starts from the session's use
src/gui/mainwindow.h, mainwindow.cpp        both Compose jobs; applyStudioPricing removed (no caller left)
tests/gui/test_mg4280_compose_limits.cpp    the person's way, MOCK behind the real chain
tests/qt/CMakeLists.txt                     named tests backlog.mg_4280.*
```

**Structure Decision**: the change stays where the two jobs and the shared budget code already are. `ProviderChainOptions`
carries the session, so the capture lists of the two job lambdas do not change: fix/mg-4227-layer2 edits those lines.

## Complexity Tracking

No violation.
