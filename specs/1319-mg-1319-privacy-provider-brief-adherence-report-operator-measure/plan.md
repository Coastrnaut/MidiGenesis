# Implementation Plan: MG-1319 Dry-run price of a role call under the real limits

**Branch**: `feat/r7-g012-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`cmdRoleRun` (src/mcp/studio/studio_roles.cpp:148) returns at its dry-run branch (line 214) before the request exists.
Move the request build (lines 223-229) above that branch, add the tool definitions exactly as `runToolLoop` does
(src/ai/provider/toolloop.cpp:40-51) through a new pure helper, and price that request with
`ws::PersistentBudgetProvider::reservationFor` (provider_budget.cpp:488), the reservation rule the real run uses through
the same binding and prices. The verdict comes from the ledger's own admission rule (`admit` in
provider_budget.cpp, used by `reserve`), offered without a write as `ProviderBudgetLedger::check`; the CLI's session-only
copy (studio_provider.cpp:218) ignores role budgets and unknown cost and is not used. Prices come from `readPrices`
(src/cli/studio/studio_audit.cpp:50), exposed in a header.

## Technical Context

**Language/Version**: C++20. **Dependencies**: ai tool loop, workspace provider budget ledger, studio CLI helpers.
**Storage**: none for the dry run (no ledger write). **Testing**: `r6_studio_roles_check` (tests/cli/studio/roles/
roles.cmake:6) gains case `dry_run_price`; registered as `backlog.cap_0033.ac01_price_dry_run_role_call_real_limit`;
`governance.interface_index` (new `prices` parameter and `price` output field) and `cli.r6_studio_roles` re-run.
**Constraints**: offline, mock only, 0 dispatch in the dry run; outputs without `--dry-run` and without `--prices`
unchanged except the added `first_reservation` field. **Scale**: one command.

## Constitution Check

Offline default and no silent fallback: PASS (provider still required, never called in the dry run). Mocks never real:
PASS. Qt-free core untouched (src/ai helper is Qt-free; studio code is in mg_studio_cli). No registry rows: PASS.
Post-design: PASS.

## Design

1. `ai::toolLoopRequest(StructuredRequest req, const std::vector<ClientTool>& tools)` in include/midigenesis/ai/toolloop.h
   returns the request with `req.tools` filled as runToolLoop does; runToolLoop calls it (no behaviour change).
2. `cmdRoleRun`: build `req` before the dry-run branch; read `--prices` (default: the 0 USD mock price as today, line 243);
   construct the binding and a `PersistentBudgetProvider` over the resolved provider without sending; `price =
   reservationFor(toolLoopRequest(req, tools))`.
3. With `--session`: `ledger.check(reservation)` (read transaction; the function `reserve` also calls) gives would_admit |
   would_refuse (+ dimension, + budget session|role); without a session `no_session`; limits and use from `sessionBudget`
   and `usage`. A small counting provider wraps the resolved provider, so `provider_calls` of the dry run is a count.
4. Real run: same prices passed to `PersistentBudgetProvider` (line 245); the answer adds `first_reservation` from the
   first attempt in the ledger (tokens and cost) so the test compares like with like.
5. Command row (line 379): add `prices` param and `price`, `first_reservation` output properties; regenerate
   interface-index.json.

## Project Structure

```text
include/midigenesis/ai/toolloop.h, src/ai/provider/toolloop.cpp      # toolLoopRequest helper
src/mcp/studio/studio_roles.cpp                                      # price block, --prices, first_reservation
include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp  # ProviderBudgetLedger::check
src/cli/studio/studio_core.cpp                                       # --prices JSON option of role run
src/cli/studio/studio_audit_file.h, studio_audit.cpp                 # readPrices exposed
tests/cli/studio/roles/roles_check.cpp, roles.cmake                  # case dry_run_price + registration
tests/resources/generated/reference/interfaces/interface-index.json (regenerated)
```

## Complexity Tracking

None.
