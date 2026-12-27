# Tasks: MG-1319 Dry-run price of a role call under the real limits

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-run-price.md

**Feature test regex**: `^(backlog\.cap_0033\.ac01_price_dry_run_role_call_real_limit|core\.r6_studio_role_run|cli\.r6_studio_roles|governance\.interface_index)$`

**Planted faults** (research.md R4), each a mode of case `dry_run_price` in tests/cli/studio/roles/roles_check.cpp:
- P1 the dry run replaced by one real call whose first reservation is reported as the price -> prices match, but the mock
  count is 1 and the ledger has a new attempt -> fails.
- P2 the priced request built without tool definitions -> input tokens differ from the real first reservation -> fails.

Mock provider only, planted test prices, a fresh temporary workspace per case, 0 outbound connections, 0 USD.

## Phase 1: Foundational

- [X] T001 Add `StructuredRequest toolLoopRequest(StructuredRequest req, const std::vector<ClientTool>& tools)` to include/midigenesis/ai/toolloop.h and make `runToolLoop` (src/ai/provider/toolloop.cpp:40-51) fill `req.tools` through it; no behaviour change (existing tool-loop tests stay green) (reader tick00, 2026-12-24: include/midigenesis/ai/toolloop.h:145, src/ai/provider/toolloop.cpp:37 and :67; test_cli_tool_loop Passed in gate 2)
- [X] T002 [P] Add `Result<AdmissionCheck> ProviderBudgetLedger::check(const ReservationRequest&)` (include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp): the read-only part of `reserve` (role budget first, then session, unknown cost included) in one shared function that `reserve` also calls; it writes nothing (reader tick00, 2026-12-24: include/midigenesis/workspace/provider_budget.h:148, src/workspace/provider_budget.cpp:355, shared admissionContext :143 used by reserve :329)
- [X] T003 [P] Declare `readPrices` (src/cli/studio/studio_audit.cpp:50) in src/cli/studio/studio_audit_file.h for reuse (reader tick00, 2026-12-24: src/cli/studio/studio_audit_file.h:18)

## Phase 2: User Story 1 - Price without sending (P1)

- [X] T004 [US1] In `cmdRoleRun` (src/mcp/studio/studio_roles.cpp:148) move the request build (lines 223-229) above the dry-run branch (line 214); read `--prices` (parsed as JSON in src/cli/studio/studio_core.cpp) with `readPrices` (default: the 0 USD price of line 243); refuse prices without a complete price for `kDefaultRequestModel` (reader tick00, 2026-12-24: src/mcp/studio/studio_roles.cpp:176-189 rolePrices via readPrices, :259; request built before the dry-run branch :331-335)
- [X] T005 [US1] In the dry-run branch build the binding as line 245 does and a `ws::PersistentBudgetProvider` over the resolved provider without sending; set `out["price"]` from `reservationFor(ai::toolLoopRequest(req, tools.value()))` plus `estimate_label` (`ai::kPreflightEstimateLabel`), and with `--session` the limits, use and `ledger.check` verdict (`would_admit` | `would_refuse` + dimension + budget; `no_session` and `limits: null` without a session); count provider sends through a counting wrapper and report that count as `provider_calls` (reader tick00, 2026-12-24: src/mcp/studio/studio_roles.cpp:200-229 priceBlock, :223 would_admit/would_refuse, :335-339 price and provider_calls)
- [X] T006 [US1] In the charged real path (lines 236-260) pass the same prices to `PersistentBudgetProvider` and add `out["first_reservation"]` (attempt id, input/output tokens, cost) from the first collected attempt's ledger record (reader tick00, 2026-12-24: src/mcp/studio/studio_roles.cpp:331-332 prices, :374 first_reservation)
- [X] T007 [US1] Add the `prices` parameter and the `price` and `first_reservation` output properties to the `role run` row (studio_roles.cpp:379); regenerate tests/resources/generated/reference/interfaces/interface-index.json (reader tick00, 2026-12-24: src/mcp/studio/studio_roles.cpp:526, :541, :545; governance.interface_index Passed in gate 2)
- [X] T008 [US1] Add case `dry_run_price` to tests/cli/studio/roles/roles_check.cpp: dry run then real run on the same fixture copy with session limits and planted prices; assert equal tokens and cost (micro-dollar), mock count 0 and ledger attempts unchanged after the dry run, a `would_refuse` session case and a used-up role budget case, each compared with the real run's refusal, a no-session case, a missing-price refusal, and plants P1-P2 (run inside the case, which requires that the comparison rejects them: P1 runs the real role run and reads its first
  reservation as the price; P2 prices the request without tool definitions; no product flag is added) (reader tick00, 2026-12-24: tests/cli/studio/roles/roles_check.cpp:276-439 with P1 :356-365 and P2 :366-371 inside the case; backlog.cap_0033.ac01_price_dry_run_role_call_real_limit Passed in gate 2)
- [X] T009 Register `backlog.cap_0033.ac01_price_dry_run_role_call_real_limit` in tests/cli/studio/roles/roles.cmake beside core.r6_studio_role_run (line 9): `COMMAND mg_core_tests r6_studio_roles_check dry_run_price "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_price"`, `PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK dry_run_price"`, TIMEOUT 600 (reader tick00, 2026-12-24: tests/cli/studio/roles/roles.cmake:15-18; Passed in gate 2 test-product.log)

## Dependencies

T001, T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Implementation Strategy

One slot, about 2 hours. Built together with MG-1348 (same files) on one group branch; MG-1319 first.
