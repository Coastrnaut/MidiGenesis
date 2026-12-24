# Outside converge: MG-1319 (dry-run price of a role call under the real limits)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
`studio role run --dry-run` prices the first tool-loop request with the real run's reservation rule, gives the ledger's
own admission verdict, sends nothing, and the real run names its first reservation; the gate test
`backlog.cap_0033.ac01_price_dry_run_role_call_real_limit` passed and compares both, with the two planted faults.
(The task boxes in tasks.md are still unticked although the work is in the code; this reader ticks nothing.)

Entry point for every row: CLI `studio role run` -> src/cli/studio/studio_core_host_main.cpp:40 `mg::studio::run` ->
src/cli/studio/studio_core.cpp:777 `run`, option mapping :1045-1049 (`--prices`), row dispatch :1371 `row->handler(inv)` ->
src/mcp/studio/studio_roles.cpp:515-517 row "role run" -> `cmdRoleRun` (:232). Test harness `runStudio`
(tests/cli/studio/roles/roles_check.cpp:167-172) calls the same `st::run`.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | cmdRoleRun builds the request (studio_roles.cpp:313-320), then in the dry-run branch :333-335 `priceBlock(inv, charged.reservationFor(ai::toolLoopRequest(req, tools)))`; the real loop uses the same `toolLoopRequest` (src/ai/provider/toolloop.cpp:37, :67); block fields :191-197 | backlog.cap_0033.ac01_price_dry_run_role_call_real_limit (tier_gate) Passed; roles_check.cpp:352 tokens and cost equal the real first reservation, :345 label | estimate label "preflight estimate (... cost from your prices) ..." (include/midigenesis/ai/budget.h:65); checked roles_check.cpp:345 | None |
| FR-002 | priceBlock :200-229: session limits, usage, `ledger.check(r)` (role budget then session), would_admit/would_refuse with dimension, budget, reason | same test, Passed; :343-344 admit with limits/use; :386-401 input/output/cost/role refusals equal the real run's refusal; :404-412 used-up session | none beyond the field values | None |
| FR-003 | CLI `--prices` (studio_core.cpp:1045-1049) -> `rolePrices` (studio_roles.cpp:176-189, called :259; refuses a missing model price) -> `PersistentBudgetProvider(..., prices)` (:330-331) used by both dry-run price and real reservation/settle | same test, Passed; :352 equal costs, :354 settled at known cost, :418-421 0 USD without prices, :424-429 missing/partial prices refused | "--prices changed nothing: without --session ..." (studio_roles.cpp:350); checked roles_check.cpp:435 | None |
| FR-004 | `SendCounter counted` wraps the provider (studio_roles.cpp:164-167, :328); dry run reports `provider_calls = counted.sends` (:339) and returns before any loop | same test, Passed; `priceProblems` :290-291 (0 requests, 0 new attempts), checked for every dry run :352, :390 | none | None |
| FR-005 | real charged path studio_roles.cpp:356-377 writes `first_reservation` (attempt, tokens, cost, label) | same test, Passed; :350-352 first_reservation is attempt 1 and equals the dry price | none | None |
| FR-006 | `is_mock: true`, `live: false` (studio_roles.cpp:301-302); mock or replay provider only (:245-249) | same test, Passed; :327 | "a price never makes the mock a real model" (schema, studio_roles.cpp:526); not text-checked | None |
| FR-007 | test registration tests/cli/studio/roles/roles.cmake:14-17 | same test, Passed; P1 :357-366 (matching price with real dispatch rejected, 2 problems), P2 :367-372 (no tool definitions rejected) | n/a | None |
| FR-008 | no metric or registry row: MG-1319 appears only in the CLI, role, budget and tool-loop files and the generated backlog | governance.interface_index (generated-staleness,tier_fast,tier_gate) Passed (the role run row's new properties are in the index) | n/a | None |
| SC-001 | as FR-001 | same test, Passed; roles_check.cpp:352 (tokens exact, cost compared in micro-dollars via `micros`, :284-289) | n/a | None |
| SC-002 | as FR-004 | same test, Passed; :290-291 and :390 for every dry run | n/a | None |
| SC-003 | as FR-007 | same test, Passed; :365-366, :372 | n/a | None |

## Gaps
- None.
