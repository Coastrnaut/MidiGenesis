# Outside converge: MG-2529

date 2026-12-24
commit fc642405e1
batch batch-00
outcome gaps (1)

CLI = src/cli/studio/studio_provider.cpp; PB = src/workspace/provider_budget.cpp; BG = tests/core_standalone/budget_guards_check.cpp
(registered tests/privacy_provider.cmake:161-162); CU = tests/cli/studio/budget_uncertainty/budget_uncertainty_check.cpp
(registered tests/cli/studio/provider/provider.cmake:68-69). Send path: `studio provider send` (CLI:1275 row) -> cmdProviderSend
(CLI:650) -> dispatchProvider (CLI:673 -> :459) -> admission (CLI:497 -> :232, eligibility) -> ledger.reserve (CLI:505 -> PB admit).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 retained context in admission | admission step reached by the send path; PB:63, :191, :348 add it; at fc642405e1 no product builder set retainedContextTokens. Since 2026-12-31 `reservationFor` sets it from `--retained-tokens N` of `studio budget check` and `studio provider send` | backlog.r8_256.ac01; tier_gate; Passed | none | yes at fc642405e1 (value never set from a product caller); built since (T021), its test not run yet |
| FR-002 cost policy | send path -> PB:89 `ws.budget.cost_policy`, PB:87 `ws.budget.cost_unknown`; CLI send reserves cost 0 (mock/replay only, CLI:219) | backlog.r8_256.ac01; tier_gate; Passed; cli.r8_256_budget_uncertainty; tier_gate; Passed | "this call's worst-case cost (...) ..." (PB:89); code checked (BG:174-175), text not | no |
| FR-003 breaker + person reset | send path -> PB:169 `ws.budget.breaker_open`; `studio budget breaker-reset` (CLI:1395) -> cmdBudgetBreakerReset (CLI:1100) -> resetBreaker (CLI:1107 -> PB:514) | backlog.r8_256.ac01; tier_gate; Passed; cli.r8_256_budget_uncertainty; Passed (CU:122-147) | "the session's call breaker is open after ..." (PB:169); dimension "breaker" checked (CU:137) | no |
| FR-004 all checks in one write txn | inside PB reserve/admit (reached by the send path) | backlog.r8_256.ac01; tier_gate; Passed (planted outside-txn BG:264-280, breakerRace(true) BG:319, :380) | none | no |
| FR-005 read-only eligibility | `studio budget check --calls` (CLI:1336) -> cmdBudgetCheck (CLI:947) -> admission (CLI:962 -> :234) -> PB:532 | backlog.r8_256.ac02; tier_gate; Passed (ledgerText before/after); cli.r8_256_budget_uncertainty; Passed (CU:111) | eligibility {eligible, calls_that_fit}; checked (CU:111) | no |
| FR-006 eligibility never admits | as FR-005; reserve stays the only admission (CLI:505) | backlog.r8_256.ac02; tier_gate; Passed (eligible-then-refused race) | none | no |
| FR-007 bounded wait, no retry | store busy timeout (include/midigenesis/workspace/store.h:615; src/workspace_qt/sqlite_store.cpp:1921) on the send path | backlog.r8_256.ac02; tier_gate; Passed (64 racers < 5 s, memory store); SQLite path by reading only | `ws.store.busy` | no |
| FR-008 uncertainty view | `studio budget uncertainty` (CLI:1372) -> cmdBudgetUncertainty (CLI:986) -> uncertaintyView (CLI:989 -> PB:561) | backlog.r8_256.ac03; tier_gate; Passed; cli.r8_256_budget_uncertainty; Passed (CU:141) | row help "reads only; sends nothing" (CLI:1372); groups checked (CU:141) | no |
| FR-009 optional fields, old route | migration src/workspace/schema/0012_provider_budget_guards.sql, sqlite_store NULL reads 0 | core.provider_budget_standalone, core.provider_budget_concurrency, core.provider_budget_crash, test_provider_budget_sqlite, core.workspace_schema_standalone; tier_gate; Passed; BG oldRoute (BG:246) | none | no |
| FR-010 no prompts/credentials in new fields | n/a (data shape): new fields are integers only (store.h:279, 0012 migration); tests use planted ledgers | backlog.r8_256.ac01..ac03; Passed | none | no |
| FR-011 CLI check/uncertainty/set/breaker-reset | rows CLI:1336, :1354, :1372, :1395 -> cmdBudgetCheck :947, cmdBudgetSet :1114, cmdBudgetUncertainty :986, cmdBudgetBreakerReset :1100 | cli.r8_256_budget_uncertainty; tier_gate; Passed | row help texts; results checked, help text not | no |
| FR-012 person-only guards | `studio budget set --max-call-cost-micros/--breaker-threshold` -> cmdBudgetSet (CLI:1124-1146) -> setGuards (PB:486) with hostActor(Cli) | backlog.r8_256.ac01; Passed (BG:169 `ws.budget.limits`); cli.r8_256_budget_uncertainty; Passed (CU:95-105) | none | no |
| SC-001 100 runs per rule | BG:118-120, :285-286, breakerRace | backlog.r8_256.ac01; tier_gate; Passed | none | no |
| SC-002 byte-identical, fit count | BG ac02 ledgerText | backlog.r8_256.ac02; tier_gate; Passed | none | no |
| SC-003 64 racers < 5 s | BG ac02 liveness | backlog.r8_256.ac02; tier_gate; Passed | none | no |
| SC-004 every attempt in one group | BG ac03 | backlog.r8_256.ac03; tier_gate; Passed | none | no |
| SC-005 MG-485 tests unchanged | n/a (regression) | core.provider_budget_standalone/_concurrency/_crash, test_provider_budget_sqlite; tier_gate; Passed | none | no |

## Gaps

- FR-001 (money), as found at fc642405e1: the admission added retained context, but no product caller passed it, so a real call was
  reserved without its retained context. Appended T021 (Phase 8: Convergence). Built on 2026-12-31: two commands pass it ("The smallest way in", below).
- Record note (not a gap): T017-T020 are still `[ ]` though the cases they ask for are in BG and pass in the gate;
  the plan's Results table still says "pending run". The study GUI split (plan: studio budget panel) is not built, by plan.

## The smallest way in for the retained context (2026-12-31; proposed here, then built)

Before this, no product call gave a retained context, so the field was always 0 and nobody could use FR-001 (ruling 581). Now a person can give it
to two commands. The ledger note of T021 is still true in one point: no call of the program itself keeps context outside its request.

- One new option, `--retained-tokens N` (0 to the ledger's limit, default 0), for `studio budget check` and `studio provider send`. Both build their
  reservation in `reservationFor` (src/cli/studio/studio_provider.cpp:211); it puts N into `retainedContextTokens`. The answer names N beside the input
  tokens. The ledger already adds and stores it (src/workspace/provider_budget.cpp:65, :555).
- What a person does: they go on with a conversation that the provider keeps, know its size, and ask whether the next call still fits the limit.
- Test: `cli.r8_256_budget_uncertainty` gets a session in which the call fits without N and is refused with it, in the check and in the send; the
  stored attempt holds N [planted: the option is read and dropped]. Without the option all answers and stored rows are as today.
- `studio provider send` reaches only a mock or a recorded answer, so nothing is paid. A paid route that keeps a conversation would have to give N
  itself; there is none today.
