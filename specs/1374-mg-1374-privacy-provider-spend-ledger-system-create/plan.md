# Implementation Plan: Honest output and input limits on every role request (MG-1374)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-1 is already enforced by code on main; this feature adds the end-to-end role-path check only. The tool loop refuses
any tool call in a reply stopped at the output or context limit (`runToolLoop`, src/ai/provider/toolloop.cpp:171-176,
MG-1954), and `askProvider` keeps the raw stop reason and counts the cut-off answer (src/orchestration/roles/role.cpp:487-
488, MG-1141). A new check drives a role through `askProvider` with a `RoleToolSession`, a mock provider and the
persistent ledger, and asserts the four AC-1 facts together.

AC-2 changes the specialist steps. `roleProviderBudget` (src/orchestration/roles/role_configuration.cpp:196) copies a
configured limit into `ProviderBudget::maxOutputTokens` but does not say it was configured, so three steps clamp it with
fixed constants: `std::min(ctx.budget.maxOutputTokens, 400)` in src/orchestration/specialists/specialist_util.cpp:155
and theorist.cpp:443, and `..., 600)` in melody_specialist.cpp:222. A new `ProviderBudget::outputLimitConfigured` flag and
one helper `stepOutputLimit(budget, stepDefault)` replace the three clamps; `askProvider` (role.cpp:439-443) and the
tool-loop guard (role.cpp:77) record each sent limit and its source in `Provenance::outputLimits`.

AC-3 adds a conservative input bound beside the heuristic `estimateInputTokensUpperBound` (src/ai/keys/budget.cpp:79):
`conservativeInputBound(req)` counts tool declarations, schemas, tool inputs and results, thinking blocks and non-ASCII
bytes at one token per byte, ASCII prose at the heuristic x 1.25, plus 600 tokens when tools are offered, and returns
nullopt for an unmeasurable content block. `BudgetedProvider::preflight` (budget.cpp:390) admits on it under an input or
cost cap; the workspace ledger reserves it when the binding budget has an input or cost limit
(`PersistentBudgetProvider::reservationFor`, src/workspace/provider_budget.cpp:489, and `admit`, provider_budget.cpp:55).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core: `include/midigenesis/ai/budget.h` + `src/ai/keys/budget.cpp` (bound, preflight),
`include/midigenesis/ai/toolloop.h` + `src/ai/provider/toolloop.cpp` (unchanged; asserted), `include/midigenesis/orchestration/role.h` +
`src/orchestration/roles/role.cpp` (ProviderBudget, Provenance, askProvider, LoopBudgetGuard), `src/orchestration/roles/role_configuration.cpp`,
`src/orchestration/specialists/{specialist_util,theorist,melody_specialist}.cpp`, `include/midigenesis/workspace/provider_budget.h` +
`src/workspace/provider_budget.cpp` (ReservationRequest, admit, reservationFor)
**Storage**: none new: the ledger attempt keeps `reserved_output_tokens` and `reserved_input_tokens` as today (no migration);
provenance JSON gains an optional `output_limits` array
**Testing**: new Qt-free program `role_limits_check` (tests/core_standalone/role_limits_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.cap_0088.ac01_partial_tool_call_never_applied`,
`backlog.cap_0088.ac02_configured_role_limit_sent`, `backlog.cap_0088.ac03_conservative_input_bound`; existing
`ai.toolloop_truncated_code`, `core.budget_estimate_vs_recorded`, `core.provider_budget_standalone`,
`core.provider_budget_concurrency` unchanged and still passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: the bound is linear in request bytes (one pass), like the heuristic
**Constraints**: mg_core stays Qt-free and network-free; mock and replay providers only; no credentials read; reservation
before send, no automatic resend, no silent provider or key switch (unchanged paths)
**Scale/Scope**: about 120 lines of product code, one test program, three test rows, fixture files

## Constitution Check

- I/II Qt-free, offline core: every change is in mg_core (src/ai, src/orchestration, src/workspace). PASS
- III Safe optional integrations: nothing new is sent; refusals happen before send; no retry, resend or switch. PASS
- V Proportionate verification: one focused program with planted faults; existing tests as regression. PASS
- VII Privacy: the bound reads request bytes in memory only; provenance stores integers and source names. PASS
- Fixture hashes: the MG-286 fixture copies are read, never rewritten; new synthetic fixtures are new files. PASS
- Spend rules: reservation before send kept; the bound only raises reservations, under caps only. PASS

Post-design re-check: PASS (no new dependency, no migration, no golden rewritten, no CLI or MCP name added).

## Project Structure

### Documentation (this feature)

```text
specs/1374-mg-1374-privacy-provider-spend-ledger-system-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  analysis.md
├── contracts/role-limits.md
└── checklists/requirements.md, checklists/spend-limits.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget.h                 # conservativeInputBound(), kToolPreambleAllowanceTokens, kInputBoundUnknownCode
src/ai/keys/budget.cpp                          # bound; BudgetedProvider::preflight uses it under input/cost caps
include/midigenesis/orchestration/role.h        # ProviderBudget::outputLimitConfigured, stepOutputLimit(), OutputLimitSent, Provenance::outputLimits
src/orchestration/roles/role.cpp                # askProvider + LoopBudgetGuard record sent limits; provenanceToJson "output_limits"
src/orchestration/roles/role_configuration.cpp  # roleProviderBudget sets outputLimitConfigured
src/orchestration/specialists/specialist_util.cpp, theorist.cpp, melody_specialist.cpp   # stepOutputLimit replaces the clamps
include/midigenesis/workspace/provider_budget.h # ReservationRequest::boundInputTokens, boundCostMicros, boundUnknown
src/workspace/provider_budget.cpp               # reservationFor fills them; admit uses them under input/cost limits
tests/core_standalone/role_limits_check.cpp     # backlog.cap_0088.ac01..ac03
tests/fixtures/spend_limits/synthetic-requests.json   # Unicode and tool-heavy synthetic requests (labelled synthetic)
tests/privacy_provider.cmake                    # program + three rows
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # only if the core filter drops the rows (check at implement)
```

**Structure Decision**: extend existing headers; no new library, no CLI or MCP name (interface index unchanged), no
migration.

**Shared with**: tests/privacy_provider.cmake is shared with every spend-ledger sibling (MG-1314, MG-1334..1338,
MG-1375..1378). include/midigenesis/workspace/provider_budget.h and src/workspace/provider_budget.cpp are also changed by
MG-1314 (`chargeBasis`, `spendSplit`) and the spec-ahead MG-2529 (`ReservationRequest::retainedContextTokens`, guards);
this plan adds only the three `bound*` fields and their use in `admit`, and names none of theirs.
include/midigenesis/ai/budget.h is read by MG-1375 (estimate-vs-reported report) and MG-1377; this plan adds only
`conservativeInputBound`, `kToolPreambleAllowanceTokens` and `kInputBoundUnknownCode`.

## Splits

- None needed. GUI display of the sent-limit source (src/gui/role_config_panel.cpp) would be a studio-window split and is
  not proposed: the provenance record and role report already carry it.
- Operator-run (never done by an agent): recording new provider-reported input counts for further Unicode or tool-heavy
  fixtures needs a live call.

## Complexity Tracking

None.
