# Implementation Plan: Concurrent budget guards beyond one reservation (MG-2529)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`ProviderBudgetLedger::reserve` (src/workspace/provider_budget.cpp:195) already admits inside one store write
transaction, calling `admit()` (provider_budget.cpp:55) for the role and session budgets. This feature adds three more
checks to that same transaction: retained-context tokens on the reservation, a per-call cost-policy ceiling and a
session call breaker. It adds two read-only ledger functions: `eligibility()` for a plan of N calls (the rule the CLI's
private `admission()` in src/cli/studio/studio_provider.cpp:218 duplicates today moves into the ledger and the CLI calls
it), and `uncertaintyView()`, which groups a session's attempts using the request journal's provider-attempt link
(migration 0006) to tell retained musical results from completed attempts without one. One new migration adds nullable
columns only, so older workspaces take the MG-485 route.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core workspace (`include/midigenesis/workspace/provider_budget.h`, `store.h`,
`request_journal.h`, `src/workspace/schema.cpp`); SQLite store in `src/workspace_qt/sqlite_store.cpp` (persists the new
columns); studio CLI `src/cli/studio/studio_provider.cpp` (`budget check`, new `budget uncertainty`, `budget set`)
**Storage**: workspace migration 0012 (next free number at implement time; 0011 is the newest on main) with nullable
columns `provider_budgets.max_call_cost_micros`, `provider_budgets.breaker_threshold`,
`provider_attempts.retained_context_tokens`; breaker reset as a `budget.breaker_reset` event
**Testing**: new program `budget_guards_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake as
`backlog.r8_256.ac01` (concurrency of retained context, cost policy, breaker), `backlog.r8_256.ac02` (eligibility and
liveness), `backlog.r8_256.ac03` (uncertainty view); CLI test `cli.r8_256_budget_uncertainty`; existing
`core.provider_budget_standalone`, `core.provider_budget_concurrency`, `core.provider_budget_crash`,
`test_provider_budget_sqlite` unchanged and still passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: 64 racing reservers all answered within 5 s (store busy timeout 5000 ms, store.h:600)
**Constraints**: mg_core stays Qt-free and network-free; no prompt, response, credential, e-mail or path stored; zero
outbound connections in tests (MemoryWorkspaceStore and planted SQLite files, mock attempts only)
**Scale/Scope**: about 200 lines in provider_budget.cpp, one migration, store columns, two CLI rows, one test program

## Constitution Check

- I/II Qt-free, offline core: ledger changes live in mg_core; the SQLite columns live in mg_workspace_qt. PASS
- III Safe optional integrations: nothing sends, retries or queues; eligibility and the view are read-only. PASS
- V Proportionate verification: one focused test program, targeted CLI test, existing MG-485 tests as regression. PASS
- VII Privacy: new fields are integers and codes only. PASS
- Studio 2.0: refusals are durable-before-send; breaker reset and cost policy are person-only actions with an event. PASS
- Migration rule: a new numbered migration; 0001..0011 untouched and their pinned SHA-256 unchanged. PASS

Post-design re-check: PASS (no new dependency, no Qt in core, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/2529-mg-2529-extends-mg-485-provider-budget-ledger/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/budget-guards.md
└── checklists/requirements.md, checklists/budget-guards.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/provider_budget.h   # ReservationRequest.retainedContextTokens, eligibility(), uncertaintyView(),
                                                  # setGuards(), resetBreaker()
include/midigenesis/workspace/store.h             # ProviderBudgetRecord guards fields, ProviderAttemptRecord.retainedContextTokens
src/workspace/provider_budget.cpp                 # admit(): retained context, cost policy, breaker; new functions
src/workspace/store.cpp                           # MemoryWorkspaceStore keeps the new fields
src/workspace/schema/0012_provider_budget_guards.sql, src/workspace/schema.cpp   # migration + pinned SHA-256
src/workspace_qt/sqlite_store.cpp                 # read/write new nullable columns
src/cli/studio/studio_provider.cpp                # budget check --calls, budget uncertainty, budget set guards
tests/core_standalone/budget_guards_check.cpp     # backlog.r8_256.ac01..ac03
tests/cli/studio/budget_uncertainty/              # cli.r8_256_budget_uncertainty
tests/privacy_provider.cmake, tests/cli/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for the new CLI command
```

**Structure Decision**: extend the existing ledger and CLI rows; no new library. The studio window display of the
uncertainty view is a GUI split (src/gui, studio window slot) and is not built here.

## Splits

- GUI split: show the uncertainty view and breaker state in the studio budget panel (src/gui/provider_studio.cpp);
  needs a new id in the studio window slot.

## Complexity Tracking

None.

### Converge table (read 2026-12-22, slot 1)

PB = src/workspace/provider_budget.cpp; BG = tests/core_standalone/budget_guards_check.cpp; CLI = src/cli/studio/studio_provider.cpp. "pending run" = the case was written after converge and has not been built yet.

| Item | Met by | Verdict |
|---|---|---|
| FR-001 | PB:63, :191, :348 (retained context added inside the admission step); BG racedRetainedContext | met in the ledger. Two commands set the value since 2026-12-31: `studio budget check` and `studio provider send`, each with `--retained-tokens N` (T021; cli.r8_256_budget_uncertainty, not run yet in this form) |
| FR-002 | PB:89 ws.budget.cost_policy in the same step; BG costPolicy, racedCostPolicy (pending run) | met |
| FR-003 | PB:169 breaker_open from stored rows; PB:497 resetBreaker with the event; BG breaker, racedBreaker (pending run) | met |
| FR-004 | every check inside the MG-485 write transaction; BG plantedOutsideTransaction and planted breaker race (pending run) | met by reading |
| FR-005 | PB:515 eligibility on a read transaction; BG ac02 and the byte-identical ledgerText check (pending run) | met |
| FR-006 | eligibility stores nothing; BG eligible-then-refused race (pending run) | met |
| FR-007 | memory store busy timeout 5000 ms (include/midigenesis/workspace/store.h:615); SQLite QSQLITE_BUSY_TIMEOUT (src/workspace_qt/sqlite_store.cpp:1921) gives ws.store.busy; BG liveness (64 racers < 5 s) | met on the memory store; the SQLite path is met by reading only |
| FR-008 | PB:544 uncertaintyView (six groups, charge, mock label); BG ac03 | met |
| FR-009 | migration 0012 nullable columns (src/workspace/schema/0012_provider_budget_guards.sql); sqlite_store.cpp:615 NULL reads 0; BG oldRoute; core.provider_budget_* pass | met |
| FR-010 | new fields are numbers only; BG planted ledgers | met |
| FR-011 | CLI:222-226 budget check --calls uses the ledger's eligibility; CLI:1127 budget uncertainty; cli.r8_256_budget_uncertainty | met |
| FR-012 | PB:469 setGuards and PB:497 resetBreaker (person only); CLI:901-936 budget set guards; breaker-reset row | met |
| SC-001 | BG 100 runs per rule (pending run) | met by reading, run pending |
| SC-002 | BG ledgerText before and after 100 eligibility checks (pending run) | met by reading, run pending |
| SC-003 | BG liveness | met |
| SC-004 | BG ac03 every attempt in exactly one group | met |
| SC-005 | core.provider_budget_standalone, _concurrency, _crash and test_provider_budget_sqlite (not yet run here) | pending run |
| US1-US3 ACs | BG ac01, ac02, ac03; cli.r8_256_budget_uncertainty | met; the new cases are pending run |

Prepared T017 (final run, after the next build): build mg_core_tests, then run
`^(backlog\.r8_256\.ac0[1-3]|cli\.r8_256_budget_uncertainty|core\.provider_budget_(standalone|concurrency|crash)|test_provider_budget_sqlite|core\.workspace_schema_standalone|governance\.(interface_index|r6_test_honesty))$`,
fill the counts here, tick T017-T020 against the run, then converge again.

## Results (T017, 2026-12-31)

Gate 37, run 20261231T091106Z at 68740bde79, every test of the regex above Passed:

| Test | No. |
|---|---|
| backlog.r8_256.ac01, ac02, ac03 | 6231, 6232, 6233 |
| cli.r8_256_budget_uncertainty | 4503 |
| core.provider_budget_standalone, _concurrency, _crash | 943, 1244, 1245 |
| test_provider_budget_sqlite | 1640 |
| core.workspace_schema_standalone | 916 |
| governance.interface_index, governance.r6_test_honesty | 883, 4645 |

So the rows above that say "pending run" have their run. Gate 37 ran before T021 was built. Since then two commands
give the retained context, with `--retained-tokens N` (row FR-001); their test cases still need a run. There is no RESUME.md to delete. Still to do: converge again.
